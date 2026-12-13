package job

import (
	"context"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// SubmitInput controls how a job is created.
type SubmitInput struct {
	MaxIterations int
	Tolerance     float64
	Mode          string
	DependsOn     string
}

// Submit creates a queued job for a simulation in the tenant.
func (s *Service) Submit(ctx context.Context, tenantID, simulationID string, input SubmitInput) (*domainjob.Job, error) {
	var created *domainjob.Job
	err := s.uow.WithinTransaction(ctx, func(ctx context.Context, repos port.Repositories) error {
		sim, err := repos.Simulations.GetByID(ctx, tenantID, simulationID)
		if err != nil {
			return err
		}
		maxIterations := input.MaxIterations
		if maxIterations <= 0 && sim.Case.Solver.MaxIterations > 0 {
			maxIterations = sim.Case.Solver.MaxIterations
		}
		tolerance := input.Tolerance
		if tolerance <= 0 {
			tolerance = sim.Case.Solver.Tolerance
		}
		mode := input.Mode
		if mode == "" {
			mode = sim.Case.Solver.Mode
		}
		if mode == "" {
			mode = "diffusion"
		}
		j, err := domainjob.New(tenantID, sim.ID, sim.Name, maxIterations, tolerance, mode)
		if err != nil {
			return err
		}
		j.DependsOn = input.DependsOn
		if err := repos.Jobs.Create(ctx, j); err != nil {
			return err
		}
		created = j
		return nil
	})
	return created, err
}
