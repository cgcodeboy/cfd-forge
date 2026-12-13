package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/middleware"
	"github.com/cgcodeboy/cfd-forge/api/response"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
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
	var caseSpec *domainsimulation.Case
	if body.Case != nil {
		boundaries := make(map[string]domainsimulation.BoundarySpec, len(body.Case.Boundaries))
		for name, boundary := range body.Case.Boundaries {
			boundaries[name] = domainsimulation.BoundarySpec{
				Type:        boundary.Type,
				Value:       boundary.Value,
				Coefficient: boundary.Coefficient,
			}
		}
		caseSpec = &domainsimulation.Case{
			Mesh:       body.Case.Mesh,
			Material:   body.Case.Material,
			Boundaries: boundaries,
			Solver: domainsimulation.SolverSpec{
				MaxIterations: body.Case.Solver.MaxIterations,
				Tolerance:     body.Case.Solver.Tolerance,
				Scheme:        body.Case.Solver.Scheme,
				Mode:          body.Case.Solver.Mode,
			},
		}
	}
	item, err := h.service.Create(r.Context(), middleware.TenantFrom(r.Context()), simapp.CreateInput{
		Name:    body.Name,
		Pack:    body.Pack,
		Mesh:    body.Mesh,
		Cores:   body.Cores,
		Backend: body.Backend,
		Case:    caseSpec,
	})
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, dto.NewSimulationResponse(item))
}

// UpdateCase saves a structured case for a simulation.
func (h *SimulationHandler) UpdateCase(w http.ResponseWriter, r *http.Request) {
	var body dto.CaseRequest
	if !decodeJSON(w, r, &body) {
		return
	}
	boundaries := make(map[string]domainsimulation.BoundarySpec, len(body.Boundaries))
	for name, boundary := range body.Boundaries {
		boundaries[name] = domainsimulation.BoundarySpec{
			Type:        boundary.Type,
			Value:       boundary.Value,
			Coefficient: boundary.Coefficient,
		}
	}
	item, err := h.service.UpdateCase(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"),
		domainsimulation.Case{
			Mesh:       body.Mesh,
			Material:   body.Material,
			Boundaries: boundaries,
			Solver: domainsimulation.SolverSpec{
				MaxIterations: body.Solver.MaxIterations,
				Tolerance:     body.Solver.Tolerance,
				Scheme:        body.Solver.Scheme,
				Mode:          body.Solver.Mode,
			},
		})
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewSimulationResponse(item))
}

// CaseVersions returns the immutable case history.
func (h *SimulationHandler) CaseVersions(w http.ResponseWriter, r *http.Request) {
	items, err := h.service.ListCaseVersions(r.Context(), middleware.TenantFrom(r.Context()), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewCaseVersionResponses(items))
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
