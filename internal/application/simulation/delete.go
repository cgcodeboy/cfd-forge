package simulation

import (
	"context"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
)

// Delete removes a simulation only when no active jobs reference it.
func (s *Service) Delete(ctx context.Context, tenantID, id string) error {
	return s.uow.WithinTransaction(ctx, func(ctx context.Context, repos port.Repositories) error {
		sim, err := repos.Simulations.GetByID(ctx, tenantID, id)
		if err != nil {
			return err
		}
		active, err := repos.Jobs.CountActiveBySimulation(ctx, sim.ID)
		if err != nil {
			return err
		}
		if err := sim.CanDelete(active); err != nil {
			return err
		}
		return repos.Simulations.Delete(ctx, tenantID, id)
	})
}
