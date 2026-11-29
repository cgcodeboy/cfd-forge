// Package simulation implements simulation-definition use cases.
package simulation

import "github.com/cgcodeboy/cfd-forge/internal/application/port"

// Service coordinates simulation reads and writes.
type Service struct {
	repos port.Repositories
	uow   port.UnitOfWork
}

// New constructs a simulation application service.
func New(repos port.Repositories, uow port.UnitOfWork) *Service {
	return &Service{repos: repos, uow: uow}
}
