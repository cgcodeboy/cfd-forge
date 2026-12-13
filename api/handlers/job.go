package handlers

import (
	"context"
	"encoding/json"
	"fmt"
	"math"
	"net/http"
	"strconv"
	"strings"
	"time"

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
		Tolerance:     body.Tolerance,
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

// Watch starts an early-stop monitor for a job. The monitor cancels the job
// when its residual falls to stop_below.
func (h *JobHandler) Watch(w http.ResponseWriter, r *http.Request) {
	raw := r.URL.Query().Get("stop_below")
	threshold, err := strconv.ParseFloat(raw, 64)
	if err != nil || threshold <= 0 {
		response.Error(w, http.StatusBadRequest, "E_INVALID", "stop_below must be positive")
		return
	}
	tenantID := middleware.TenantFrom(r.Context())
	jobID := r.PathValue("id")
	go func() {
		_, _ = h.service.Watch(context.Background(), tenantID, jobID, threshold, 100*time.Millisecond, time.Minute)
	}()
	response.JSON(w, http.StatusAccepted, map[string]any{
		"status": "watching", "job_id": jobID, "stop_below": threshold,
	})
}

// Restart creates a new job from a terminal one.
func (h *JobHandler) Restart(w http.ResponseWriter, r *http.Request) {
	item, err := h.service.Restart(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, dto.NewJobResponse(item))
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

// Events streams job snapshots as server-sent events until the job reaches a
// terminal state or the client disconnects.
func (h *JobHandler) Events(w http.ResponseWriter, r *http.Request) {
	flusher, ok := w.(http.Flusher)
	if !ok {
		response.Error(w, http.StatusInternalServerError, "E_STREAM", "streaming is not supported")
		return
	}
	tenantID := middleware.TenantFrom(r.Context())
	jobID := r.PathValue("id")
	w.Header().Set("Content-Type", "text/event-stream")
	w.Header().Set("Cache-Control", "no-cache")
	w.Header().Set("Connection", "keep-alive")
	w.WriteHeader(http.StatusOK)
	flusher.Flush()

	alertBelow := math.Inf(-1)
	if raw := r.URL.Query().Get("alert_below"); raw != "" {
		if value, err := strconv.ParseFloat(raw, 64); err == nil {
			alertBelow = value
		}
	}
	alertSent := false
	ticker := time.NewTicker(300 * time.Millisecond)
	defer ticker.Stop()
	for {
		item, err := h.service.Get(r.Context(), tenantID, jobID)
		if err != nil {
			payload, _ := json.Marshal(map[string]string{"error": err.Error()})
			_, _ = fmt.Fprintf(w, "event: error\ndata: %s\n\n", payload)
			flusher.Flush()
			return
		}
		payload, err := json.Marshal(dto.NewJobResponse(item))
		if err != nil {
			return
		}
		_, _ = fmt.Fprintf(w, "event: job\ndata: %s\n\n", payload)
		flusher.Flush()
		if !alertSent && !math.IsInf(alertBelow, -1) && item.Residual <= alertBelow {
			alertPayload, _ := json.Marshal(map[string]any{
				"residual": item.Residual, "threshold": alertBelow, "iterations": item.Iterations,
			})
			_, _ = fmt.Fprintf(w, "event: alert\ndata: %s\n\n", alertPayload)
			flusher.Flush()
			alertSent = true
		}
		if item.Status.IsTerminal() {
			_, _ = fmt.Fprint(w, "event: done\ndata: {}\n\n")
			flusher.Flush()
			return
		}
		select {
		case <-r.Context().Done():
			return
		case <-ticker.C:
		}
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
