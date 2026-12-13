package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/middleware"
	"github.com/cgcodeboy/cfd-forge/api/response"
	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
)

// IndustryRunHandler turns an industry package into a reproducible case and
// submits the generic solver. Package-specific industrial validation is still
// outside this reference workflow.
type IndustryRunHandler struct {
	registry    *industry.Registry
	simulations *simapp.Service
	jobs        *jobapp.Service
}

func NewIndustryRunHandler(registry *industry.Registry, simulations *simapp.Service, jobs *jobapp.Service) *IndustryRunHandler {
	return &IndustryRunHandler{registry: registry, simulations: simulations, jobs: jobs}
}

type industryRunRequest struct {
	Name          string  `json:"name"`
	Mesh          string  `json:"mesh"`
	Cores         int     `json:"cores"`
	Backend       string  `json:"backend"`
	MaxIterations int     `json:"max_iterations"`
	Tolerance     float64 `json:"tolerance"`
}

// Run creates a simulation from the package preset and submits a job.
func (h *IndustryRunHandler) Run(w http.ResponseWriter, r *http.Request) {
	id := r.PathValue("id")
	pkg, err := h.registry.Get(id)
	if err != nil {
		response.Error(w, http.StatusNotFound, "E_NOT_FOUND", "industry package not found")
		return
	}
	var body industryRunRequest
	if !decodeOptionalJSON(w, r, &body) {
		return
	}
	if body.Name == "" {
		body.Name = pkg.Name + " run"
	}
	if body.Mesh == "" {
		body.Mesh = "0.1M hex"
	}
	if body.Cores <= 0 {
		body.Cores = 4
	}
	if body.Backend == "" {
		body.Backend = "CPU"
	}
	simulation, err := h.simulations.Create(r.Context(), middleware.TenantFrom(r.Context()), simapp.CreateInput{
		Name: body.Name, Pack: id, Mesh: body.Mesh, Cores: body.Cores, Backend: body.Backend,
	})
	if err != nil {
		response.FromError(w, err)
		return
	}
	job, err := h.jobs.Submit(r.Context(), middleware.TenantFrom(r.Context()), simulation.ID, jobapp.SubmitInput{
		MaxIterations: body.MaxIterations, Tolerance: body.Tolerance,
	})
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, map[string]any{
		"package_id": pkg.ID,
		"simulation": dto.NewSimulationResponse(simulation),
		"job":        dto.NewJobResponse(job),
	})
}
