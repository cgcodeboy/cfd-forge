package plugin

import (
	"context"

	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

// Disable disables an installed plugin.
func (s *Service) Disable(ctx context.Context, id string) (*domainplugin.Plugin, error) {
	return s.setEnabled(ctx, id, false)
}
