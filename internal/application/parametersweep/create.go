package parametersweep

import (
	"context"

	domainsweep "github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
)

// CreateInput is the application input for a parameter sweep.
type CreateInput struct {
	SimulationID string
	Name         string
	Parameter    string
	Values       []string
}

// Create validates the simulation and persists an idle sweep.
func (s *Service) Create(ctx context.Context, tenantID string, input CreateInput) (*domainsweep.ParameterSweep, error) {
	if _, err := s.repos.Simulations.GetByID(ctx, tenantID, input.SimulationID); err != nil {
		return nil, err
	}
	sweep, err := domainsweep.New(tenantID, input.SimulationID, input.Name, input.Parameter, input.Values)
	if err != nil {
		return nil, err
	}
	if err := s.repos.Sweeps.Create(ctx, sweep); err != nil {
		return nil, err
	}
	return sweep, nil
}
