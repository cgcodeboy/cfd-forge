package simulation

import (
	"context"
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/identity"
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
	if s.repos.CaseVersions != nil {
		version := &domainsimulation.CaseVersion{
			ID: identity.New("case"), TenantID: tenantID, SimulationID: sim.ID,
			Version: sim.Version, Case: sim.Case, CreatedAt: time.Now().UTC(),
		}
		if err := s.repos.CaseVersions.Create(ctx, version); err != nil {
			return nil, err
		}
	}
	return sim, nil
}
