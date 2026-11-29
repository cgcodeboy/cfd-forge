package engine

import "context"

// Runner advances jobs until the context is cancelled.
type Runner interface {
	Run(ctx context.Context)
}
