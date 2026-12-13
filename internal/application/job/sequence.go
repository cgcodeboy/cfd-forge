package job

import (
	"context"
	"errors"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

var ErrEmptySequence = errors.New("solver sequence must contain at least one step")

// SequenceStep is one mode in a solver-driver sequence.
type SequenceStep struct {
	Mode          string
	MaxIterations int
	Tolerance     float64
}

// SubmitSequence creates one queued job per step. The runner executes them
// independently; dependency ordering is intentionally left to the caller in
// this reference driver.
func (s *Service) SubmitSequence(ctx context.Context, tenantID, simulationID string,
	steps []SequenceStep) ([]*domainjob.Job, error) {
	if len(steps) == 0 {
		return nil, ErrEmptySequence
	}
	jobs := make([]*domainjob.Job, 0, len(steps))
	for _, step := range steps {
		job, err := s.Submit(ctx, tenantID, simulationID, SubmitInput{
			MaxIterations: step.MaxIterations, Tolerance: step.Tolerance, Mode: step.Mode,
		})
		if err != nil {
			return nil, err
		}
		jobs = append(jobs, job)
	}
	return jobs, nil
}
