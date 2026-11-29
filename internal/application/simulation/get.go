package simulation

import (
	"context"

	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// Get returns one simulation.
func (s *Service) Get(ctx context.Context, tenantID, id string) (*domainsimulation.Simulation, error) {
	return s.repos.Simulations.GetByID(ctx, tenantID, id)
}
