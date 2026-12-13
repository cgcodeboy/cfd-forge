package dto

import (
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

type CaseVersionResponse struct {
	ID           string       `json:"id"`
	SimulationID string       `json:"simulation_id"`
	Version      int          `json:"version"`
	Case         CaseResponse `json:"case"`
	CreatedAt    time.Time    `json:"created_at"`
}

func NewCaseVersionResponse(version *simulation.CaseVersion) CaseVersionResponse {
	return CaseVersionResponse{
		ID: version.ID, SimulationID: version.SimulationID,
		Version: version.Version, Case: caseResponse(version.Case),
		CreatedAt: version.CreatedAt,
	}
}

func NewCaseVersionResponses(items []*simulation.CaseVersion) []CaseVersionResponse {
	out := make([]CaseVersionResponse, 0, len(items))
	for _, item := range items {
		out = append(out, NewCaseVersionResponse(item))
	}
	return out
}
