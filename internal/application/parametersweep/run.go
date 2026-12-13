package parametersweep

import (
	"context"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	domainsweep "github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
)

const designPointIterations = 40

// Run creates one queued job per design point and records the sweep as
// running. Job creation and the sweep update share one transaction.
func (s *Service) Run(ctx context.Context, tenantID, id string) (*View, error) {
	var updated *domainsweep.ParameterSweep
	err := s.uow.WithinTransaction(ctx, func(ctx context.Context, repos port.Repositories) error {
		sweep, err := repos.Sweeps.GetByID(ctx, tenantID, id)
		if err != nil {
			return err
		}
		sim, err := repos.Simulations.GetByID(ctx, tenantID, sweep.SimulationID)
		if err != nil {
			return err
		}
		jobIDs := make([]string, 0, len(sweep.Values))
		for _, value := range sweep.Values {
			pointName := sim.Name + " · " + sweep.Parameter + "=" + value
			j, err := domainjob.New(tenantID, sim.ID, pointName, designPointIterations, sim.Case.Solver.Tolerance, sim.Case.Solver.Mode)
			if err != nil {
				return err
			}
			if err := repos.Jobs.Create(ctx, j); err != nil {
				return err
			}
			jobIDs = append(jobIDs, j.ID)
		}
		if err := sweep.Start(jobIDs); err != nil {
			return err
		}
		if err := repos.Sweeps.Update(ctx, sweep); err != nil {
			return err
		}
		updated = sweep
		return nil
	})
	if err != nil {
		return nil, err
	}
	return s.view(ctx, updated)
}
