// Package plugin implements installed-plugin use cases.
package plugin

import "github.com/cgcodeboy/cfd-forge/internal/application/port"

// Service coordinates plugin registry operations.
type Service struct {
	repos port.Repositories
	uow   port.UnitOfWork
}

// New constructs a plugin application service.
func New(repos port.Repositories, uow port.UnitOfWork) *Service {
	return &Service{repos: repos, uow: uow}
}
