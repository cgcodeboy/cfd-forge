package parametersweep

import "context"

// List returns sweeps with derived status.
func (s *Service) List(ctx context.Context, tenantID string) ([]*View, error) {
	sweeps, err := s.repos.Sweeps.List(ctx, tenantID)
	if err != nil {
		return nil, err
	}
	views := make([]*View, 0, len(sweeps))
	for _, sweep := range sweeps {
		view, err := s.view(ctx, sweep)
		if err != nil {
			return nil, err
		}
		views = append(views, view)
	}
	return views, nil
}
