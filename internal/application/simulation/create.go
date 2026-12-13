package simulation

import (
	"context"
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/identity"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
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
	} else if preset, ok := industry.PresetForPack(input.Pack); ok {
		boundaries := make(map[string]domainsimulation.BoundarySpec, len(preset.Boundaries))
		for name, boundary := range preset.Boundaries {
			boundaries[name] = domainsimulation.BoundarySpec{Type: boundary.Type, Value: boundary.Value}
		}
		sim.Case = domainsimulation.Case{
			Mesh:       sim.Mesh,
			Material:   preset.Material,
			Boundaries: boundaries,
			Solver: domainsimulation.SolverSpec{
				MaxIterations: sim.Case.Solver.MaxIterations,
				Tolerance:     sim.Case.Solver.Tolerance,
				Scheme:        sim.Case.Solver.Scheme,
				Mode:          preset.SolverMode,
			},
		}
	}
	// The initial slice has no separate geometry/mesh validation workflow yet.
	// A created definition is therefore immediately submittable.
	sim.MarkReady()
	if err := s.repos.Simulations.Create(ctx, sim); err != nil {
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
