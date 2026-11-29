// Package dto contains HTTP request and response shapes. Domain entities are
// never serialized directly.
package dto

import (
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// CreateSimulationRequest is the body accepted by POST /api/v1/simulations.
type CreateSimulationRequest struct {
	Name    string `json:"name"`
	Pack    string `json:"pack"`
	Mesh    string `json:"mesh"`
	Cores   int    `json:"cores"`
	Backend string `json:"backend"`
}

// SimulationResponse is the API representation of a simulation.
type SimulationResponse struct {
	ID        string    `json:"id"`
	TenantID  string    `json:"tenant_id"`
	Name      string    `json:"name"`
	Pack      string    `json:"pack"`
	Mesh      string    `json:"mesh"`
	Cores     int       `json:"cores"`
	Backend   string    `json:"backend"`
	Status    string    `json:"status"`
	Version   int       `json:"version"`
	CreatedAt time.Time `json:"created_at"`
	UpdatedAt time.Time `json:"updated_at"`
}

// NewSimulationResponse maps a domain simulation to its API shape.
func NewSimulationResponse(s *simulation.Simulation) SimulationResponse {
	return SimulationResponse{
		ID:        s.ID,
		TenantID:  s.TenantID,
		Name:      s.Name,
		Pack:      s.Pack,
		Mesh:      s.Mesh,
		Cores:     s.Cores,
		Backend:   s.Backend,
		Status:    string(s.Status),
		Version:   s.Version,
		CreatedAt: s.CreatedAt,
		UpdatedAt: s.UpdatedAt,
	}
}

// NewSimulationResponses maps a slice of simulations.
func NewSimulationResponses(items []*simulation.Simulation) []SimulationResponse {
	out := make([]SimulationResponse, 0, len(items))
	for _, item := range items {
		out = append(out, NewSimulationResponse(item))
	}
	return out
}
