package handlers

import (
	"context"
	"net/http"
	"strconv"
	"strings"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/middleware"
	"github.com/cgcodeboy/cfd-forge/api/response"
	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

// JobHandler serves job lifecycle endpoints.
type JobHandler struct {
	service *jobapp.Service
}

// NewJobHandler constructs a job handler.
func NewJobHandler(service *jobapp.Service) *JobHandler {
	return &JobHandler{service: service}
}

// List returns jobs visible to the request tenant.
func (h *JobHandler) List(w http.ResponseWriter, r *http.Request) {
	status := domainjob.Status(strings.ToUpper(r.URL.Query().Get("status")))
	if status != "" && !validJobStatus(status) {
		response.Error(w, http.StatusBadRequest, "E_INVALID", "unknown job status")
		return
	}
	filter := domainjob.Filter{
		SimulationID: r.URL.Query().Get("simulation_id"),
		Status:       status,
	}
	if raw := r.URL.Query().Get("limit"); raw != "" {
		if limit, err := strconv.Atoi(raw); err == nil {
			filter.Limit = limit
		}
	}
	items, err := h.service.List(r.Context(), middleware.TenantFrom(r.Context()), filter)
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewJobResponses(items))
}

// Get returns one job.
func (h *JobHandler) Get(w http.ResponseWriter, r *http.Request) {
	item, err := h.service.Get(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewJobResponse(item))
}

// Submit creates a new queued job for a simulation.
func (h *JobHandler) Submit(w http.ResponseWriter, r *http.Request) {
	var body dto.SubmitJobRequest
	if !decodeOptionalJSON(w, r, &body) {
		return
	}
	item, err := h.service.Submit(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"), jobapp.SubmitInput{
		MaxIterations: body.MaxIterations,
	})
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, dto.NewJobResponse(item))
}

// Pause suspends a running job.
func (h *JobHandler) Pause(w http.ResponseWriter, r *http.Request) {
	h.transition(w, r, h.service.Pause)
}

// Resume restarts a paused job.
func (h *JobHandler) Resume(w http.ResponseWriter, r *http.Request) {
	h.transition(w, r, h.service.Resume)
}

// Cancel stops a non-terminal job.
func (h *JobHandler) Cancel(w http.ResponseWriter, r *http.Request) {
	h.transition(w, r, h.service.Cancel)
}

// Restart creates a new job from a terminal one.
func (h *JobHandler) Restart(w http.ResponseWriter, r *http.Request) {
	h.transition(w, r, h.service.Restart)
}

func validJobStatus(status domainjob.Status) bool {
	switch status {
	case domainjob.StatusQueued, domainjob.StatusStaging, domainjob.StatusRunning,
		domainjob.StatusPaused, domainjob.StatusFinalizing, domainjob.StatusSucceeded,
		domainjob.StatusFailed, domainjob.StatusCancelled:
		return true
	default:
		return false
	}
}

func (h *JobHandler) transition(w http.ResponseWriter, r *http.Request, apply func(ctx context.Context, tenantID, id string) (*domainjob.Job, error)) {
	item, err := apply(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewJobResponse(item))
}
