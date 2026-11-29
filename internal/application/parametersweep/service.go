// Package parametersweep implements design-point batch use cases.
package parametersweep

import "github.com/cgcodeboy/cfd-forge/internal/application/port"

// Service coordinates parameter-sweep reads and runs.
type Service struct {
	repos port.Repositories
	uow   port.UnitOfWork
}

// New constructs a parameter-sweep application service.
func New(repos port.Repositories, uow port.UnitOfWork) *Service {
	return &Service{repos: repos, uow: uow}
}
