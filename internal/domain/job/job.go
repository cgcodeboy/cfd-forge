// Package job defines an execution of a simulation. A Job owns the run
// lifecycle and its convergence summary; it never owns the simulation
// definition itself.
package job

import (
	"context"
	"errors"
	"math"
	"strconv"
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/identity"
)

// Status is the job lifecycle state.
type Status string

const (
	StatusQueued     Status = "QUEUED"
	StatusStaging    Status = "STAGING"
	StatusRunning    Status = "RUNNING"
	StatusPaused     Status = "PAUSED"
	StatusFinalizing Status = "FINALIZING"
	StatusSucceeded  Status = "SUCCEEDED"
	StatusFailed     Status = "FAILED"
	StatusCancelled  Status = "CANCELLED"
)

var (
	ErrNotFound          = errors.New("job not found")
	ErrInvalidTransition = errors.New("job status transition is not allowed")
	ErrConflict          = errors.New("job was modified by another operation")
	ErrInvalidIterations = errors.New("max iterations must be positive")
	ErrInvalidTolerance  = errors.New("tolerance must be between 0 and 1")
	ErrInvalidMode       = errors.New("solver mode is not supported")
)

// IsTerminal reports whether the job has reached a final state.
func (s Status) IsTerminal() bool {
	return s == StatusSucceeded || s == StatusFailed || s == StatusCancelled
}

// IsActive reports whether the job still consumes a worker or queue slot.
func (s Status) IsActive() bool {
	return s == StatusQueued || s == StatusStaging || s == StatusRunning || s == StatusFinalizing
}

// Job is one execution of a simulation.
type Job struct {
	ID             string
	TenantID       string
	SimulationID   string
	SimulationName string
	Status         Status
	Progress       int
	Iterations     int
	MaxIterations  int
	Tolerance      float64
	Mode           string
	Residual       float64
	Message        string
	Logs           []string
	RestartOf      string
	DependsOn      string
	CreatedAt      time.Time
	UpdatedAt      time.Time
	StartedAt      time.Time
	FinishedAt     time.Time
}

// New creates a queued job. Zero controls use defaults.
func New(tenantID, simulationID, simulationName string, maxIterations int, tolerance float64, mode string) (*Job, error) {
	if maxIterations <= 0 {
		maxIterations = 60
	}
	if maxIterations > 10000 {
		return nil, ErrInvalidIterations
	}
	if tolerance <= 0 {
		tolerance = 1e-6
	}
	if tolerance > 1 {
		return nil, ErrInvalidTolerance
	}
	if mode == "" {
		mode = "diffusion"
	}
	if !ValidMode(mode) {
		return nil, ErrInvalidMode
	}
	now := time.Now().UTC()
	j := &Job{
		ID:             identity.New("job"),
		TenantID:       tenantID,
		SimulationID:   simulationID,
		SimulationName: simulationName,
		Status:         StatusQueued,
		MaxIterations:  maxIterations,
		Tolerance:      tolerance,
		Mode:           mode,
		Residual:       1,
		CreatedAt:      now,
		UpdatedAt:      now,
	}
	j.appendLog(now, "job queued")
	return j, nil
}

// ValidMode reports whether the engine supports a solver mode.
func ValidMode(mode string) bool {
	switch mode {
	case "diffusion", "projection", "simple", "k-epsilon", "sst", "euler", "energy", "reacting":
		return true
	default:
		return false
	}
}

// MarkStaging allocates a worker for a queued job.
func (j *Job) MarkStaging(now time.Time) error {
	if j.Status != StatusQueued {
		return ErrInvalidTransition
	}
	j.Status = StatusStaging
	j.UpdatedAt = now
	j.appendLog(now, "staging: preparing engine workspace")
	return nil
}

// MarkRunning starts the outer iteration loop.
func (j *Job) MarkRunning(now time.Time) error {
	if j.Status != StatusStaging {
		return ErrInvalidTransition
	}
	j.Status = StatusRunning
	j.StartedAt = now
	j.UpdatedAt = now
	j.appendLog(now, "running: outer iteration loop started")
	return nil
}

// Advance moves a running job forward by step outer iterations.
func (j *Job) Advance(now time.Time, step int) error {
	if j.Status != StatusRunning {
		return ErrInvalidTransition
	}
	if step <= 0 {
		step = 1
	}
	j.Iterations += step
	if j.Iterations > j.MaxIterations {
		j.Iterations = j.MaxIterations
	}
	j.Progress = int(math.Round(float64(j.Iterations) / float64(j.MaxIterations) * 100))
	j.Residual = residualAt(j.Iterations, j.MaxIterations)
	j.UpdatedAt = now
	if j.Iterations%6 == 0 || j.Iterations >= j.MaxIterations {
		j.appendLog(now, "outer iteration "+strconv.Itoa(j.Iterations)+" residual "+strconv.FormatFloat(j.Residual, 'e', 2, 64))
	}
	return nil
}

// AppendLog records an engine log line without changing execution state.
func (j *Job) AppendLog(now time.Time, line string) {
	j.UpdatedAt = now
	j.appendLog(now, line)
}

// RecordIteration applies an iteration reported by the compute engine.
func (j *Job) RecordIteration(now time.Time, iterations int, residual float64, logLine string) error {
	if j.Status != StatusRunning {
		return ErrInvalidTransition
	}
	if iterations < 0 {
		return ErrInvalidIterations
	}
	if iterations > j.MaxIterations {
		iterations = j.MaxIterations
	}
	j.Iterations = iterations
	j.Progress = int(math.Round(float64(j.Iterations) / float64(j.MaxIterations) * 100))
	j.Residual = residual
	j.UpdatedAt = now
	if logLine != "" {
		j.appendLog(now, logLine)
	}
	return nil
}

// Finish marks a running job as successfully converged. The caller supplies
// the final residual through RecordIteration or directly on the entity.
func (j *Job) Finish(now time.Time) error {
	if j.Status != StatusRunning && j.Status != StatusFinalizing {
		return ErrInvalidTransition
	}
	j.Status = StatusSucceeded
	j.Progress = 100
	j.Message = "converged"
	j.FinishedAt = now
	j.UpdatedAt = now
	j.appendLog(now, "succeeded: converged")
	return nil
}

// Fail records a terminal execution error.
func (j *Job) Fail(now time.Time, message string) error {
	if j.Status.IsTerminal() {
		return ErrInvalidTransition
	}
	j.Status = StatusFailed
	j.Message = message
	j.FinishedAt = now
	j.UpdatedAt = now
	j.appendLog(now, "failed: "+message)
	return nil
}

// Pause suspends a running job.
func (j *Job) Pause(now time.Time) error {
	if j.Status != StatusRunning {
		return ErrInvalidTransition
	}
	j.Status = StatusPaused
	j.UpdatedAt = now
	j.appendLog(now, "paused")
	return nil
}

// Resume restarts a paused job.
func (j *Job) Resume(now time.Time) error {
	if j.Status != StatusPaused {
		return ErrInvalidTransition
	}
	j.Status = StatusRunning
	j.UpdatedAt = now
	j.appendLog(now, "resumed")
	return nil
}

// Cancel stops a job that has not reached a terminal state.
func (j *Job) Cancel(now time.Time) error {
	if j.Status.IsTerminal() {
		return ErrInvalidTransition
	}
	j.Status = StatusCancelled
	j.Message = "cancelled"
	j.FinishedAt = now
	j.UpdatedAt = now
	j.appendLog(now, "cancelled")
	return nil
}

// CanRestart reports whether the job can be used as a checkpoint source.
func (j *Job) CanRestart() bool {
	return j.Status.IsTerminal()
}

func (j *Job) appendLog(now time.Time, text string) {
	j.Logs = append(j.Logs, now.Format("15:04:05")+" "+text)
	if len(j.Logs) > 100 {
		j.Logs = j.Logs[len(j.Logs)-100:]
	}
}

func residualAt(iterations, max int) float64 {
	if max <= 0 {
		return 1
	}
	t := float64(iterations) / float64(max)
	v := math.Pow(10, -6*t)
	if v < 1e-9 {
		return 1e-9
	}
	return v
}

// Filter narrows a job list query. Zero values mean "no filter".
type Filter struct {
	SimulationID string
	Status       Status
	Limit        int
}

// Repository is the persistence port for Job.
type Repository interface {
	Create(ctx context.Context, j *Job) error
	GetByID(ctx context.Context, tenantID, id string) (*Job, error)
	List(ctx context.Context, tenantID string, filter Filter) ([]*Job, error)
	ListActive(ctx context.Context) ([]*Job, error)
	Update(ctx context.Context, j *Job, expected Status) error
	CountActiveBySimulation(ctx context.Context, simulationID string) (int, error)
}
