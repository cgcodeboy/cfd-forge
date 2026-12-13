package dto

import (
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// SubmitJobRequest is the body accepted by POST /api/v1/simulations/{id}/jobs.
type SubmitJobRequest struct {
	MaxIterations int     `json:"max_iterations"`
	Tolerance     float64 `json:"tolerance,omitempty"`
}

// JobResponse is the API representation of a job.
type JobResponse struct {
	ID             string     `json:"id"`
	TenantID       string     `json:"tenant_id"`
	SimulationID   string     `json:"simulation_id"`
	SimulationName string     `json:"simulation_name"`
	Status         string     `json:"status"`
	Progress       int        `json:"progress"`
	Iterations     int        `json:"iterations"`
	MaxIterations  int        `json:"max_iterations"`
	Tolerance      float64    `json:"tolerance"`
	Mode           string     `json:"mode"`
	Residual       float64    `json:"residual"`
	Message        string     `json:"message,omitempty"`
	Logs           []string   `json:"logs,omitempty"`
	RestartOf      string     `json:"restart_of,omitempty"`
	DependsOn      string     `json:"depends_on,omitempty"`
	CreatedAt      time.Time  `json:"created_at"`
	UpdatedAt      time.Time  `json:"updated_at"`
	StartedAt      *time.Time `json:"started_at,omitempty"`
	FinishedAt     *time.Time `json:"finished_at,omitempty"`
}

// NewJobResponse maps a domain job to its API shape.
func NewJobResponse(j *job.Job) JobResponse {
	return JobResponse{
		ID:             j.ID,
		TenantID:       j.TenantID,
		SimulationID:   j.SimulationID,
		SimulationName: j.SimulationName,
		Status:         string(j.Status),
		Progress:       j.Progress,
		Iterations:     j.Iterations,
		MaxIterations:  j.MaxIterations,
		Tolerance:      j.Tolerance,
		Mode:           j.Mode,
		Residual:       j.Residual,
		Message:        j.Message,
		Logs:           j.Logs,
		RestartOf:      j.RestartOf,
		DependsOn:      j.DependsOn,
		CreatedAt:      j.CreatedAt,
		UpdatedAt:      j.UpdatedAt,
		StartedAt:      timeOrNil(j.StartedAt),
		FinishedAt:     timeOrNil(j.FinishedAt),
	}
}

func timeOrNil(t time.Time) *time.Time {
	if t.IsZero() {
		return nil
	}
	return &t
}

// NewJobResponses maps a slice of jobs.
func NewJobResponses(items []*job.Job) []JobResponse {
	out := make([]JobResponse, 0, len(items))
	for _, item := range items {
		out = append(out, NewJobResponse(item))
	}
	return out
}
