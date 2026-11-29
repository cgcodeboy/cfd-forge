// Package job implements job submission and lifecycle use cases.
package job

import "github.com/cgcodeboy/cfd-forge/internal/application/port"

// Service coordinates job reads and state transitions.
type Service struct {
	repos port.Repositories
	uow   port.UnitOfWork
}

// New constructs a job application service.
func New(repos port.Repositories, uow port.UnitOfWork) *Service {
	return &Service{repos: repos, uow: uow}
}
