package simulation

import (
	"context"

	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// ListCaseVersions returns the immutable case history for a simulation.
func (s *Service) ListCaseVersions(ctx context.Context, tenantID, id string) ([]*domainsimulation.CaseVersion, error) {
	if _, err := s.repos.Simulations.GetByID(ctx, tenantID, id); err != nil {
		return nil, err
	}
	return s.repos.CaseVersions.List(ctx, tenantID, id)
}
