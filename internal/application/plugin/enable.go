package plugin

import (
	"context"

	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

// Enable enables an installed plugin.
func (s *Service) Enable(ctx context.Context, id string) (*domainplugin.Plugin, error) {
	return s.setEnabled(ctx, id, true)
}
