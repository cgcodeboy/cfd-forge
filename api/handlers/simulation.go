package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/middleware"
	"github.com/cgcodeboy/cfd-forge/api/response"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
)

// SimulationHandler serves simulation-definition endpoints.
type SimulationHandler struct {
	service *simapp.Service
}

// NewSimulationHandler constructs a simulation handler.
func NewSimulationHandler(service *simapp.Service) *SimulationHandler {
	return &SimulationHandler{service: service}
}

// List returns simulations visible to the request tenant.
func (h *SimulationHandler) List(w http.ResponseWriter, r *http.Request) {
	items, err := h.service.List(r.Context(), middleware.TenantFrom(r.Context()))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewSimulationResponses(items))
}

// Create creates a draft simulation.
func (h *SimulationHandler) Create(w http.ResponseWriter, r *http.Request) {
	var body dto.CreateSimulationRequest
	if !decodeJSON(w, r, &body) {
		return
	}
	item, err := h.service.Create(r.Context(), middleware.TenantFrom(r.Context()), simapp.CreateInput{
		Name:    body.Name,
		Pack:    body.Pack,
		Mesh:    body.Mesh,
		Cores:   body.Cores,
		Backend: body.Backend,
	})
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, dto.NewSimulationResponse(item))
}

// Get returns one simulation.
func (h *SimulationHandler) Get(w http.ResponseWriter, r *http.Request) {
	item, err := h.service.Get(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewSimulationResponse(item))
}

// Delete removes one simulation.
func (h *SimulationHandler) Delete(w http.ResponseWriter, r *http.Request) {
	if err := h.service.Delete(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id")); err != nil {
		response.FromError(w, err)
		return
	}
	w.WriteHeader(http.StatusNoContent)
}
