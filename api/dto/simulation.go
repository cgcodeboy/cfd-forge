// Package dto contains HTTP request and response shapes. Domain entities are
// never serialized directly.
package dto

import (
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// BoundaryRequest is one named boundary in a case.
type BoundaryRequest struct {
	Type        string  `json:"type"`
	Value       float64 `json:"value"`
	Coefficient float64 `json:"coefficient,omitempty"`
}

// SolverRequest is the numerical control block of a case.
type SolverRequest struct {
	MaxIterations int     `json:"max_iterations"`
	Tolerance     float64 `json:"tolerance"`
	Scheme        string  `json:"scheme"`
	Mode          string  `json:"mode"`
}

// CaseRequest is the structured case input accepted by the API.
type CaseRequest struct {
	Mesh       string                     `json:"mesh"`
	Material   string                     `json:"material"`
	Boundaries map[string]BoundaryRequest `json:"boundaries"`
	Solver     SolverRequest              `json:"solver"`
}

// CreateSimulationRequest is the body accepted by POST /api/v1/simulations.
type CreateSimulationRequest struct {
	Name    string       `json:"name"`
	Pack    string       `json:"pack"`
	Mesh    string       `json:"mesh"`
	Cores   int          `json:"cores"`
	Backend string       `json:"backend"`
	Case    *CaseRequest `json:"case,omitempty"`
}

// SimulationResponse is the API representation of a simulation.
type SimulationResponse struct {
	ID        string       `json:"id"`
	TenantID  string       `json:"tenant_id"`
	Name      string       `json:"name"`
	Pack      string       `json:"pack"`
	Mesh      string       `json:"mesh"`
	Cores     int          `json:"cores"`
	Backend   string       `json:"backend"`
	Case      CaseResponse `json:"case"`
	Status    string       `json:"status"`
	Version   int          `json:"version"`
	CreatedAt time.Time    `json:"created_at"`
	UpdatedAt time.Time    `json:"updated_at"`
}

// CaseResponse is the API representation of a structured case.
type CaseResponse struct {
	Mesh       string                     `json:"mesh"`
	Material   string                     `json:"material"`
	Boundaries map[string]BoundaryRequest `json:"boundaries"`
	Solver     SolverRequest              `json:"solver"`
}

func caseResponse(c simulation.Case) CaseResponse {
	boundaries := make(map[string]BoundaryRequest, len(c.Boundaries))
	for name, boundary := range c.Boundaries {
		boundaries[name] = BoundaryRequest{
			Type:        boundary.Type,
			Value:       boundary.Value,
			Coefficient: boundary.Coefficient,
		}
	}
	return CaseResponse{
		Mesh:       c.Mesh,
		Material:   c.Material,
		Boundaries: boundaries,
		Solver: SolverRequest{
			MaxIterations: c.Solver.MaxIterations,
			Tolerance:     c.Solver.Tolerance,
			Scheme:        c.Solver.Scheme,
			Mode:          c.Solver.Mode,
		},
	}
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
		Case:      caseResponse(s.Case),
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
