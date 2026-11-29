package parametersweep

import "context"

// Get returns one sweep with derived status.
func (s *Service) Get(ctx context.Context, tenantID, id string) (*View, error) {
	sweep, err := s.repos.Sweeps.GetByID(ctx, tenantID, id)
	if err != nil {
		return nil, err
	}
	return s.view(ctx, sweep)
}
