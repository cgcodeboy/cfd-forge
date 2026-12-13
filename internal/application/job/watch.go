package job

import (
	"context"
	"errors"
	"time"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

var ErrWatchTimeout = errors.New("job watch timed out")
var ErrInvalidThreshold = errors.New("watch threshold must be positive")

// Watch polls a job and cancels it when the residual drops to the threshold.
// It returns the terminal job or the cancelled job. This is the reference
// early-stop monitor for the control plane.
func (s *Service) Watch(ctx context.Context, tenantID, id string, threshold float64,
	interval, timeout time.Duration) (*domainjob.Job, error) {
	if threshold <= 0.0 {
		return nil, ErrInvalidThreshold
	}
	if interval <= 0 {
		interval = 100 * time.Millisecond
	}
	if timeout <= 0 {
		timeout = time.Minute
	}
	deadline := time.NewTimer(timeout)
	defer deadline.Stop()
	ticker := time.NewTicker(interval)
	defer ticker.Stop()
	for {
		item, err := s.Get(ctx, tenantID, id)
		if err != nil {
			return nil, err
		}
		if item.Status.IsTerminal() {
			return item, nil
		}
		if item.Residual <= threshold {
			return s.Cancel(ctx, tenantID, id)
		}
		select {
		case <-ctx.Done():
			return nil, ctx.Err()
		case <-deadline.C:
			return nil, ErrWatchTimeout
		case <-ticker.C:
		}
	}
}
