package engine

import (
	"bufio"
	"context"
	"errors"
	"fmt"
	"io"
	"log/slog"
	"os"
	"os/exec"
	"path/filepath"
	"strconv"
	"strings"
	"sync"
	"syscall"
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// ProcessConfig configures the external engine runner.
type ProcessConfig struct {
	Binary      string
	Plugin      string
	ModelPlugin string
	Mode        string
	WorkDir     string
	Tolerance   float64
	NX          int
	NY          int
}

// ProcessRunner launches the C++ engine for each job and streams its stdout
// into the job store. It supports pause/resume through SIGSTOP/SIGCONT and
// cancel through process termination.
type ProcessRunner struct {
	jobs    job.Repository
	config  ProcessConfig
	logger  *slog.Logger
	mu      sync.Mutex
	handles map[string]*processHandle
}

type processHandle struct {
	cmd    *exec.Cmd
	paused bool
}

const processTickInterval = 500 * time.Millisecond

// NewProcessRunner constructs an external engine runner.
func NewProcessRunner(jobs job.Repository, config ProcessConfig, logger *slog.Logger) *ProcessRunner {
	return &ProcessRunner{
		jobs:    jobs,
		config:  config,
		logger:  logger,
		handles: make(map[string]*processHandle),
	}
}

// Run blocks until the context is cancelled.
func (r *ProcessRunner) Run(ctx context.Context) {
	ticker := time.NewTicker(processTickInterval)
	defer ticker.Stop()
	defer r.killAll()

	r.tick(ctx)
	for {
		select {
		case <-ctx.Done():
			return
		case <-ticker.C:
			r.tick(ctx)
		}
	}
}

func (r *ProcessRunner) tick(ctx context.Context) {
	active, err := r.jobs.ListActive(ctx)
	if err != nil {
		r.logger.Error("list active jobs for engine runner", "error", err)
		return
	}
	for _, j := range active {
		if !dependencyReady(ctx, r.jobs, j) {
			continue
		}
		if j.Status == job.StatusPaused {
			continue
		}
		if r.hasHandle(j.ID) {
			continue
		}
		if err := r.launch(ctx, j); err != nil {
			r.logger.Error("launch engine", "job_id", j.ID, "error", err)
			r.fail(ctx, j, err)
		}
	}
}

func (r *ProcessRunner) launch(ctx context.Context, j *job.Job) error {
	now := time.Now().UTC()
	if j.Status == job.StatusQueued {
		expected := j.Status
		if err := j.MarkStaging(now); err != nil {
			return err
		}
		if err := r.jobs.Update(ctx, j, expected); err != nil {
			return err
		}
	}
	if j.Status == job.StatusStaging {
		expected := j.Status
		if err := j.MarkRunning(now); err != nil {
			return err
		}
		if err := r.jobs.Update(ctx, j, expected); err != nil {
			return err
		}
	}
	if j.Status != job.StatusRunning {
		return fmt.Errorf("cannot launch job in status %s", j.Status)
	}

	outputDir := filepath.Join(r.config.WorkDir, j.ID)
	if err := os.MkdirAll(outputDir, 0o755); err != nil {
		return fmt.Errorf("create job output directory: %w", err)
	}
	args := []string{
		"--job-id", j.ID,
		"--nx", strconv.Itoa(r.config.NX),
		"--ny", strconv.Itoa(r.config.NY),
		"--max-iter", strconv.Itoa(j.MaxIterations),
		"--tol", strconv.FormatFloat(func() float64 {
			if j.Tolerance > 0 {
				return j.Tolerance
			}
			return r.config.Tolerance
		}(), 'g', -1, 64),
		"--output", outputDir,
	}
	mode := j.Mode
	if mode == "" {
		mode = r.config.Mode
	}
	if mode != "" {
		args = append(args, "--mode", mode)
	}
	if r.config.Plugin != "" {
		args = append(args, "--plugin", r.config.Plugin)
	}
	if r.config.ModelPlugin != "" {
		args = append(args, "--model-plugin", r.config.ModelPlugin)
	}
	if j.RestartOf != "" {
		args = append(args, "--restart", filepath.Join(r.config.WorkDir, j.RestartOf, "checkpoint.bin"))
	}

	cmd := exec.Command(r.config.Binary, args...)
	stdout, err := cmd.StdoutPipe()
	if err != nil {
		return fmt.Errorf("engine stdout pipe: %w", err)
	}
	stderr, err := cmd.StderrPipe()
	if err != nil {
		return fmt.Errorf("engine stderr pipe: %w", err)
	}
	if err := cmd.Start(); err != nil {
		return fmt.Errorf("start engine: %w", err)
	}
	r.mu.Lock()
	r.handles[j.ID] = &processHandle{cmd: cmd}
	r.mu.Unlock()
	r.logger.Info("engine started", "job_id", j.ID, "pid", cmd.Process.Pid)
	go r.watch(ctx, j.ID, j.TenantID, cmd, stdout, stderr)
	return nil
}

func (r *ProcessRunner) watch(ctx context.Context, jobID, tenantID string, cmd *exec.Cmd, stdout, stderr io.Reader) {
	defer r.removeHandle(jobID)

	lines := make(chan string, 128)
	var readers sync.WaitGroup
	readers.Add(2)
	go scanLines(stdout, lines, &readers)
	go scanLines(stderr, lines, &readers)

	waitResult := make(chan error, 1)
	go func() {
		readers.Wait()
		close(lines)
		waitResult <- cmd.Wait()
		close(waitResult)
	}()

	ticker := time.NewTicker(300 * time.Millisecond)
	defer ticker.Stop()

	for {
		select {
		case <-ctx.Done():
			_ = cmd.Process.Kill()
			return
		case line, ok := <-lines:
			if !ok {
				lines = nil
				continue
			}
			r.handleLine(ctx, tenantID, jobID, line)
		case err := <-waitResult:
			// The process can exit while stdout lines are still buffered. Drain
			// them before finalizing so the stored final iteration is correct.
			if lines != nil {
				for buffered := range lines {
					r.handleLine(ctx, tenantID, jobID, buffered)
				}
			}
			r.finish(ctx, tenantID, jobID, err)
			return
		case <-ticker.C:
			if err := r.control(ctx, tenantID, jobID); err != nil {
				r.logger.Debug("engine control", "job_id", jobID, "error", err)
			}
		}
	}
}

func scanLines(reader io.Reader, lines chan<- string, wait *sync.WaitGroup) {
	defer wait.Done()
	scanner := bufio.NewScanner(reader)
	scanner.Buffer(make([]byte, 64*1024), 1024*1024)
	for scanner.Scan() {
		lines <- scanner.Text()
	}
}

func (r *ProcessRunner) control(ctx context.Context, tenantID, jobID string) error {
	j, err := r.jobs.GetByID(ctx, tenantID, jobID)
	if err != nil {
		return err
	}
	r.mu.Lock()
	handle := r.handles[jobID]
	r.mu.Unlock()
	if handle == nil || handle.cmd.Process == nil {
		return nil
	}
	if j.Status.IsTerminal() {
		return handle.cmd.Process.Kill()
	}
	if j.Status == job.StatusPaused && !handle.paused {
		if err := handle.cmd.Process.Signal(syscall.SIGSTOP); err != nil {
			return err
		}
		handle.paused = true
		return nil
	}
	if j.Status == job.StatusRunning && handle.paused {
		if err := handle.cmd.Process.Signal(syscall.SIGCONT); err != nil {
			return err
		}
		handle.paused = false
	}
	return nil
}

func (r *ProcessRunner) handleLine(ctx context.Context, tenantID, jobID, line string) {
	line = strings.TrimSpace(line)
	if line == "" {
		return
	}
	fields := strings.Fields(line)
	if len(fields) >= 4 && fields[0] == "iter" {
		iterations, err := strconv.Atoi(fields[1])
		if err == nil {
			residual, parseErr := strconv.ParseFloat(fields[3], 64)
			if parseErr == nil {
				r.recordIteration(ctx, tenantID, jobID, iterations, residual, line)
				return
			}
		}
	}
	if len(fields) >= 5 && fields[0] == "done" && fields[1] == "iterations" {
		iterations, err := strconv.Atoi(fields[2])
		if err == nil && len(fields) >= 5 {
			residual, parseErr := strconv.ParseFloat(fields[4], 64)
			if parseErr == nil {
				r.recordIteration(ctx, tenantID, jobID, iterations, residual, line)
				return
			}
		}
	}
	r.appendLog(ctx, tenantID, jobID, line)
}

func (r *ProcessRunner) recordIteration(ctx context.Context, tenantID, jobID string, iterations int, residual float64, line string) {
	j, err := r.jobs.GetByID(ctx, tenantID, jobID)
	if err != nil || j.Status != job.StatusRunning {
		return
	}
	expected := j.Status
	if err := j.RecordIteration(time.Now().UTC(), iterations, residual, line); err != nil {
		r.logger.Debug("record iteration", "job_id", jobID, "error", err)
		return
	}
	if err := r.jobs.Update(ctx, j, expected); err != nil && !errors.Is(err, job.ErrConflict) {
		r.logger.Error("update job iteration", "job_id", jobID, "error", err)
	}
}

func (r *ProcessRunner) appendLog(ctx context.Context, tenantID, jobID, line string) {
	j, err := r.jobs.GetByID(ctx, tenantID, jobID)
	if err != nil {
		return
	}
	expected := j.Status
	j.AppendLog(time.Now().UTC(), line)
	if err := r.jobs.Update(ctx, j, expected); err != nil && !errors.Is(err, job.ErrConflict) {
		r.logger.Error("append job log", "job_id", jobID, "error", err)
	}
}

func (r *ProcessRunner) finish(ctx context.Context, tenantID, jobID string, waitErr error) {
	j, err := r.jobs.GetByID(ctx, tenantID, jobID)
	if err != nil {
		r.logger.Error("get job after engine exit", "job_id", jobID, "error", err)
		return
	}
	if j.Status.IsTerminal() {
		return
	}
	now := time.Now().UTC()
	if waitErr == nil {
		expected := j.Status
		if err := j.Finish(now); err != nil {
			r.logger.Error("finish job", "job_id", jobID, "error", err)
			return
		}
		if err := r.jobs.Update(ctx, j, expected); err != nil && !errors.Is(err, job.ErrConflict) {
			r.logger.Error("persist finished job", "job_id", jobID, "error", err)
		}
		return
	}
	message := waitErr.Error()
	var exitErr *exec.ExitError
	if errors.As(waitErr, &exitErr) {
		message = fmt.Sprintf("engine exited with code %d", exitErr.ExitCode())
	}
	r.failWithMessage(ctx, j, message)
}

func (r *ProcessRunner) fail(ctx context.Context, j *job.Job, cause error) {
	r.failWithMessage(ctx, j, cause.Error())
}

func (r *ProcessRunner) failWithMessage(ctx context.Context, j *job.Job, message string) {
	if j.Status.IsTerminal() {
		return
	}
	expected := j.Status
	if err := j.Fail(time.Now().UTC(), message); err != nil {
		return
	}
	if err := r.jobs.Update(ctx, j, expected); err != nil && !errors.Is(err, job.ErrConflict) {
		r.logger.Error("persist failed job", "job_id", j.ID, "error", err)
	}
}

func (r *ProcessRunner) hasHandle(jobID string) bool {
	r.mu.Lock()
	defer r.mu.Unlock()
	_, ok := r.handles[jobID]
	return ok
}

func (r *ProcessRunner) removeHandle(jobID string) {
	r.mu.Lock()
	defer r.mu.Unlock()
	delete(r.handles, jobID)
}

func (r *ProcessRunner) killAll() {
	r.mu.Lock()
	defer r.mu.Unlock()
	for _, handle := range r.handles {
		if handle.cmd.Process != nil {
			_ = handle.cmd.Process.Kill()
		}
	}
}
