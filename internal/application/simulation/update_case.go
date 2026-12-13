package simulation

import (
	"context"

	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// UpdateCase saves a new structured case for an existing simulation.
func (s *Service) UpdateCase(ctx context.Context, tenantID, id string, caseSpec domainsimulation.Case) (*domainsimulation.Simulation, error) {
	sim, err := s.repos.Simulations.GetByID(ctx, tenantID, id)
	if err != nil {
		return nil, err
	}
	sim.UpdateCase(caseSpec)
	if err := s.repos.Simulations.Update(ctx, sim); err != nil {
		return nil, err
	}
	return sim, nil
}
