package job

import (
	"context"
	"time"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// Cancel stops a non-terminal job.
func (s *Service) Cancel(ctx context.Context, tenantID, id string) (*domainjob.Job, error) {
	return s.transition(ctx, tenantID, id, func(j *domainjob.Job, now time.Time) error {
		return j.Cancel(now)
	})
}
