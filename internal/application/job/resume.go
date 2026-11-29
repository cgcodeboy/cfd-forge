package job

import (
	"context"
	"time"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// Resume restarts a paused job.
func (s *Service) Resume(ctx context.Context, tenantID, id string) (*domainjob.Job, error) {
	return s.transition(ctx, tenantID, id, func(j *domainjob.Job, now time.Time) error {
		return j.Resume(now)
	})
}
