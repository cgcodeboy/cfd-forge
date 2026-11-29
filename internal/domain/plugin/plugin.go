// Package plugin defines installed plugin metadata. Loading shared libraries
// is an infrastructure concern; the domain only owns identity and state.
package plugin

import (
	"context"
	"errors"
	"strings"
	"time"
)

const (
	// HostABI is the ABI version accepted by this control plane.
	HostABI = "1.2"
)

var (
	ErrNotFound      = errors.New("plugin not found")
	ErrIDRequired    = errors.New("plugin id is required")
	ErrNameRequired  = errors.New("plugin name is required")
	ErrABIMismatch   = errors.New("plugin ABI is not compatible with host")
	ErrAlreadyExists = errors.New("plugin is already installed")
)

// Plugin is an installed extension package.
type Plugin struct {
	ID          string
	Name        string
	Version     string
	Layer       string
	ABI         string
	Enabled     bool
	Signed      bool
	Description string
	CreatedAt   time.Time
}

// New validates and creates plugin metadata.
func New(id, name, version, layer, abi string, signed bool, description string) (*Plugin, error) {
	p := &Plugin{
		ID:          strings.TrimSpace(id),
		Name:        strings.TrimSpace(name),
		Version:     strings.TrimSpace(version),
		Layer:       strings.TrimSpace(layer),
		ABI:         strings.TrimSpace(abi),
		Enabled:     true,
		Signed:      signed,
		Description: strings.TrimSpace(description),
		CreatedAt:   time.Now().UTC(),
	}
	switch {
	case p.ID == "":
		return nil, ErrIDRequired
	case p.Name == "":
		return nil, ErrNameRequired
	case p.ABI != HostABI:
		return nil, ErrABIMismatch
	}
	return p, nil
}

// SetEnabled changes the loaded/enabled state.
func (p *Plugin) SetEnabled(enabled bool) { p.Enabled = enabled }

// Repository is the persistence port for Plugin.
type Repository interface {
	Create(ctx context.Context, p *Plugin) error
	GetByID(ctx context.Context, id string) (*Plugin, error)
	List(ctx context.Context) ([]*Plugin, error)
	SetEnabled(ctx context.Context, id string, enabled bool) error
	Delete(ctx context.Context, id string) error
}
