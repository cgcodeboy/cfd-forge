package dto

import (
	"time"

	sweepapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
	"github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
)

// CreateParameterSweepRequest is the body accepted by POST /api/v1/parameter-sweeps.
type CreateParameterSweepRequest struct {
	SimulationID string   `json:"simulation_id"`
	Name         string   `json:"name"`
	Parameter    string   `json:"parameter"`
	Values       []string `json:"values"`
}

// ParameterSweepResponse is the API representation of a sweep and its jobs.
type ParameterSweepResponse struct {
	ID           string    `json:"id"`
	TenantID     string    `json:"tenant_id"`
	SimulationID string    `json:"simulation_id"`
	Name         string    `json:"name"`
	Parameter    string    `json:"parameter"`
	Values       []string  `json:"values"`
	JobIDs       []string  `json:"job_ids"`
	Status       string    `json:"status"`
	CreatedAt    time.Time `json:"created_at"`
}

// NewParameterSweepResponse maps a sweep view to its API shape.
func NewParameterSweepResponse(view *sweepapp.View) ParameterSweepResponse {
	return NewParameterSweepResponseWithStatus(view.Sweep, view.Status)
}

// NewParameterSweepResponseWithStatus maps a domain sweep and derived status.
func NewParameterSweepResponseWithStatus(s *parametersweep.ParameterSweep, status parametersweep.Status) ParameterSweepResponse {
	return ParameterSweepResponse{
		ID:           s.ID,
		TenantID:     s.TenantID,
		SimulationID: s.SimulationID,
		Name:         s.Name,
		Parameter:    s.Parameter,
		Values:       s.Values,
		JobIDs:       s.JobIDs,
		Status:       string(status),
		CreatedAt:    s.CreatedAt,
	}
}

// NewParameterSweepResponses maps sweep views.
func NewParameterSweepResponses(views []*sweepapp.View) []ParameterSweepResponse {
	out := make([]ParameterSweepResponse, 0, len(views))
	for _, view := range views {
		out = append(out, NewParameterSweepResponse(view))
	}
	return out
}
