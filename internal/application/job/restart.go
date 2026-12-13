package job

import (
	"context"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// Restart creates a new queued job that resumes from a terminal job's
// checkpoint. The initial version records lineage without reading a real
// checkpoint.
func (s *Service) Restart(ctx context.Context, tenantID, id string) (*domainjob.Job, error) {
	var created *domainjob.Job
	err := s.uow.WithinTransaction(ctx, func(ctx context.Context, repos port.Repositories) error {
		previous, err := repos.Jobs.GetByID(ctx, tenantID, id)
		if err != nil {
			return err
		}
		if !previous.CanRestart() {
			return fmt.Errorf("%w: job is not in a terminal state", domainjob.ErrInvalidTransition)
		}
		sim, err := repos.Simulations.GetByID(ctx, tenantID, previous.SimulationID)
		if err != nil {
			return err
		}
		next, err := domainjob.New(tenantID, sim.ID, sim.Name, previous.MaxIterations, previous.Tolerance, previous.Mode)
		if err != nil {
			return err
		}
		next.RestartOf = previous.ID
		if err := repos.Jobs.Create(ctx, next); err != nil {
			return err
		}
		created = next
		return nil
	})
	return created, err
}
