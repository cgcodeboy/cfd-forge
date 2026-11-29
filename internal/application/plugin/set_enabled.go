package plugin

import (
	"context"

	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

func (s *Service) setEnabled(ctx context.Context, id string, enabled bool) (*domainplugin.Plugin, error) {
	p, err := s.repos.Plugins.GetByID(ctx, id)
	if err != nil {
		return nil, err
	}
	p.SetEnabled(enabled)
	if err := s.repos.Plugins.SetEnabled(ctx, id, enabled); err != nil {
		return nil, err
	}
	return p, nil
}
