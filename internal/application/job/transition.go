package job

import (
	"context"
	"time"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// transition is the shared optimistic transition path for pause/resume/cancel.
func (s *Service) transition(ctx context.Context, tenantID, id string, apply func(*domainjob.Job, time.Time) error) (*domainjob.Job, error) {
	j, err := s.repos.Jobs.GetByID(ctx, tenantID, id)
	if err != nil {
		return nil, err
	}
	expected := j.Status
	if err := apply(j, time.Now().UTC()); err != nil {
		return nil, err
	}
	if err := s.repos.Jobs.Update(ctx, j, expected); err != nil {
		return nil, err
	}
	return j, nil
}
