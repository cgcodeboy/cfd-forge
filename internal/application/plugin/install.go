package plugin

import (
	"context"
	"errors"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

// InstallInput is the metadata required to register a plugin.
type InstallInput struct {
	ID          string
	Name        string
	Version     string
	Layer       string
	ABI         string
	Signed      bool
	Description string
}

// Install validates ABI compatibility and registers an enabled plugin.
func (s *Service) Install(ctx context.Context, input InstallInput) (*domainplugin.Plugin, error) {
	p, err := domainplugin.New(input.ID, input.Name, input.Version, input.Layer, input.ABI, input.Signed, input.Description)
	if err != nil {
		return nil, err
	}
	err = s.uow.WithinTransaction(ctx, func(ctx context.Context, repos port.Repositories) error {
		if _, err := repos.Plugins.GetByID(ctx, p.ID); err == nil {
			return domainplugin.ErrAlreadyExists
		} else if !errors.Is(err, domainplugin.ErrNotFound) {
			return err
		}
		return repos.Plugins.Create(ctx, p)
	})
	if err != nil {
		return nil, err
	}
	return p, nil
}
