package engine

import (
	"context"

	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// Runner advances jobs until the context is cancelled.
type Runner interface {
	Run(ctx context.Context)
}

func dependencyReady(ctx context.Context, jobs job.Repository, item *job.Job) bool {
	if item.DependsOn == "" {
		return true
	}
	dependency, err := jobs.GetByID(ctx, item.TenantID, item.DependsOn)
	if err != nil {
		return false
	}
	return dependency.Status.IsTerminal()
}
