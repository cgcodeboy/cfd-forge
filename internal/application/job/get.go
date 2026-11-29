package job

import (
	"context"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// Get returns one job.
func (s *Service) Get(ctx context.Context, tenantID, id string) (*domainjob.Job, error) {
	return s.repos.Jobs.GetByID(ctx, tenantID, id)
}
