// Package engine contains the engine boundary. The initial runner simulates
// job progress in-process; it will be replaced by the C++ engine launcher.
package engine

import (
	"context"
	"errors"
	"log/slog"
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

const (
	tickInterval  = 700 * time.Millisecond
	iterationStep = 6
)

// SimulatedRunner advances queued/running jobs with a deterministic residual curve.
type SimulatedRunner struct {
	jobs     job.Repository
	logger   *slog.Logger
	interval time.Duration
}

// NewSimulatedRunner constructs the in-process simulated runner.
func NewSimulatedRunner(jobs job.Repository, logger *slog.Logger) *SimulatedRunner {
	return &SimulatedRunner{jobs: jobs, logger: logger, interval: tickInterval}
}

// Run blocks until the context is cancelled.
func (r *SimulatedRunner) Run(ctx context.Context) {
	ticker := time.NewTicker(r.interval)
	defer ticker.Stop()
	for {
		select {
		case <-ctx.Done():
			return
		case <-ticker.C:
			r.tick(ctx)
		}
	}
}

func (r *SimulatedRunner) tick(ctx context.Context) {
	active, err := r.jobs.ListActive(ctx)
	if err != nil {
		r.logger.Error("list active jobs", "error", err)
		return
	}
	now := time.Now().UTC()
	for _, j := range active {
		if !dependencyReady(ctx, r.jobs, j) {
			continue
		}
		expected := j.Status
		switch j.Status {
		case job.StatusQueued:
			if now.Sub(j.CreatedAt) < tickInterval {
				continue
			}
			if err := j.MarkStaging(now); err != nil {
				r.logger.Error("mark job staging", "job_id", j.ID, "error", err)
				continue
			}
		case job.StatusStaging:
			if now.Sub(j.UpdatedAt) < tickInterval {
				continue
			}
			if err := j.MarkRunning(now); err != nil {
				r.logger.Error("mark job running", "job_id", j.ID, "error", err)
				continue
			}
		case job.StatusRunning:
			if now.Sub(j.UpdatedAt) < tickInterval {
				continue
			}
			if err := j.Advance(now, iterationStep); err != nil {
				r.logger.Error("advance job", "job_id", j.ID, "error", err)
				continue
			}
			if j.Iterations >= j.MaxIterations {
				if err := j.Finish(now); err != nil {
					r.logger.Error("finish job", "job_id", j.ID, "error", err)
					continue
				}
			}
		default:
			continue
		}
		if err := r.jobs.Update(ctx, j, expected); err != nil {
			if errors.Is(err, job.ErrConflict) {
				r.logger.Debug("job changed while advancing", "job_id", j.ID)
				continue
			}
			r.logger.Error("update job", "job_id", j.ID, "error", err)
		}
	}
}
