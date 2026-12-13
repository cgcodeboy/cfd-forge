package simulation

import (
	"context"

	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// CreateInput is the application input for creating a simulation.
type CreateInput struct {
	Name    string
	Pack    string
	Mesh    string
	Cores   int
	Backend string
	Case    *domainsimulation.Case
}

// Create persists a new draft simulation.
func (s *Service) Create(ctx context.Context, tenantID string, input CreateInput) (*domainsimulation.Simulation, error) {
	sim, err := domainsimulation.New(tenantID, input.Name, input.Pack, input.Mesh, input.Cores, input.Backend)
	if err != nil {
		return nil, err
	}
	if input.Case != nil {
		sim.Case = *input.Case
		if sim.Case.Mesh == "" {
			sim.Case.Mesh = sim.Mesh
		}
	}
	// The initial slice has no separate geometry/mesh validation workflow yet.
	// A created definition is therefore immediately submittable.
	sim.MarkReady()
	if err := s.repos.Simulations.Create(ctx, sim); err != nil {
		return nil, err
	}
	return sim, nil
}
