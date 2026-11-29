package simulation

import (
	"context"

	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// List returns all simulations visible to the tenant.
func (s *Service) List(ctx context.Context, tenantID string) ([]*domainsimulation.Simulation, error) {
	return s.repos.Simulations.List(ctx, tenantID)
}
