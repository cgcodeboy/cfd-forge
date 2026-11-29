package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/middleware"
	"github.com/cgcodeboy/cfd-forge/api/response"
	sweepapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
)

// ParameterSweepHandler serves design-point batch endpoints.
type ParameterSweepHandler struct {
	service *sweepapp.Service
}

// NewParameterSweepHandler constructs a parameter-sweep handler.
func NewParameterSweepHandler(service *sweepapp.Service) *ParameterSweepHandler {
	return &ParameterSweepHandler{service: service}
}

// List returns sweeps for the request tenant.
func (h *ParameterSweepHandler) List(w http.ResponseWriter, r *http.Request) {
	views, err := h.service.List(r.Context(), middleware.TenantFrom(r.Context()))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewParameterSweepResponses(views))
}

// Create persists an idle sweep.
func (h *ParameterSweepHandler) Create(w http.ResponseWriter, r *http.Request) {
	var body dto.CreateParameterSweepRequest
	if !decodeJSON(w, r, &body) {
		return
	}
	sweep, err := h.service.Create(r.Context(), middleware.TenantFrom(r.Context()), sweepapp.CreateInput{
		SimulationID: body.SimulationID,
		Name:         body.Name,
		Parameter:    body.Parameter,
		Values:       body.Values,
	})
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, dto.NewParameterSweepResponseWithStatus(sweep, sweep.Status))
}

// Get returns one sweep.
func (h *ParameterSweepHandler) Get(w http.ResponseWriter, r *http.Request) {
	view, err := h.service.Get(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewParameterSweepResponse(view))
}

// Run expands all design points into jobs.
func (h *ParameterSweepHandler) Run(w http.ResponseWriter, r *http.Request) {
	view, err := h.service.Run(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewParameterSweepResponse(view))
}
