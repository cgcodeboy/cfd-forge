package plugin

import (
	"context"

	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

// List returns installed plugins.
func (s *Service) List(ctx context.Context) ([]*domainplugin.Plugin, error) {
	return s.repos.Plugins.List(ctx)
}
