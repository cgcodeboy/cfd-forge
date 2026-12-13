// Package port defines the persistence and transaction contracts used by the
// application layer. Implementations live in internal/infrastructure.
package port

import (
	"context"

	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
	"github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
	"github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// Repositories is the set of persistence ports used by application services.
type Repositories struct {
	Simulations  simulation.Repository
	CaseVersions simulation.CaseVersionRepository
	Jobs         job.Repository
	Sweeps       parametersweep.Repository
	Plugins      plugin.Repository
}

// UnitOfWork runs a function inside a database transaction and supplies
// transaction-bound repositories. Returning an error rolls the transaction
// back.
type UnitOfWork interface {
	WithinTransaction(ctx context.Context, fn func(context.Context, Repositories) error) error
}
