package dto

import (
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

// InstallPluginRequest is the body accepted by POST /api/v1/plugins.
type InstallPluginRequest struct {
	ID          string `json:"id"`
	Name        string `json:"name"`
	Version     string `json:"version"`
	Layer       string `json:"layer"`
	ABI         string `json:"abi"`
	Signed      bool   `json:"signed"`
	Description string `json:"description"`
}

// PluginResponse is the API representation of an installed plugin.
type PluginResponse struct {
	ID          string    `json:"id"`
	Name        string    `json:"name"`
	Version     string    `json:"version"`
	Layer       string    `json:"layer"`
	ABI         string    `json:"abi"`
	Enabled     bool      `json:"enabled"`
	Signed      bool      `json:"signed"`
	Description string    `json:"description"`
	CreatedAt   time.Time `json:"created_at"`
}

// NewPluginResponse maps a domain plugin.
func NewPluginResponse(p *plugin.Plugin) PluginResponse {
	return PluginResponse{
		ID:          p.ID,
		Name:        p.Name,
		Version:     p.Version,
		Layer:       p.Layer,
		ABI:         p.ABI,
		Enabled:     p.Enabled,
		Signed:      p.Signed,
		Description: p.Description,
		CreatedAt:   p.CreatedAt,
	}
}

// NewPluginResponses maps a slice of plugins.
func NewPluginResponses(items []*plugin.Plugin) []PluginResponse {
	out := make([]PluginResponse, 0, len(items))
	for _, item := range items {
		out = append(out, NewPluginResponse(item))
	}
	return out
}
