package plugin

import "context"

// Uninstall removes a plugin registration.
func (s *Service) Uninstall(ctx context.Context, id string) error {
	return s.repos.Plugins.Delete(ctx, id)
}
