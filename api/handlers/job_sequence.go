package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/middleware"
	"github.com/cgcodeboy/cfd-forge/api/response"
	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
)

type solverSequenceRequest struct {
	Steps []struct {
		Mode          string  `json:"mode"`
		MaxIterations int     `json:"max_iterations"`
		Tolerance     float64 `json:"tolerance"`
	} `json:"steps"`
}

// RunSequence submits one job per solver-driver step.
func (h *JobHandler) RunSequence(w http.ResponseWriter, r *http.Request) {
	var body solverSequenceRequest
	if !decodeJSON(w, r, &body) {
		return
	}
	steps := make([]jobapp.SequenceStep, 0, len(body.Steps))
	for _, step := range body.Steps {
		steps = append(steps, jobapp.SequenceStep{
			Mode: step.Mode, MaxIterations: step.MaxIterations, Tolerance: step.Tolerance,
		})
	}
	jobs, err := h.service.SubmitSequence(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"), steps)
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, dto.NewJobResponses(jobs))
}
