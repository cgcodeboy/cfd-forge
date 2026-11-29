package job

import (
	"context"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// List returns jobs visible to the tenant, optionally filtered.
func (s *Service) List(ctx context.Context, tenantID string, filter domainjob.Filter) ([]*domainjob.Job, error) {
	return s.repos.Jobs.List(ctx, tenantID, filter)
}
