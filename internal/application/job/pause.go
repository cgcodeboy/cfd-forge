package job

import (
	"context"
	"time"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// Pause suspends a running job.
func (s *Service) Pause(ctx context.Context, tenantID, id string) (*domainjob.Job, error) {
	return s.transition(ctx, tenantID, id, func(j *domainjob.Job, now time.Time) error {
		return j.Pause(now)
	})
}
