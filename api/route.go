package api

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/handlers"
)

func registerRoutes(mux *http.ServeMux, deps Dependencies) {
	simulations := handlers.NewSimulationHandler(deps.Simulations)
	jobs := handlers.NewJobHandler(deps.Jobs)
	plugins := handlers.NewPluginHandler(deps.Plugins)
	sweeps := handlers.NewParameterSweepHandler(deps.Sweeps)
	industry := handlers.NewIndustryHandler(deps.Industry)
	industryRun := handlers.NewIndustryRunHandler(deps.Industry, deps.Simulations, deps.Jobs)

	mux.HandleFunc("GET /healthz", handlers.Health)

	mux.HandleFunc("GET /api/v1/simulations", simulations.List)
	mux.HandleFunc("POST /api/v1/simulations", simulations.Create)
	mux.HandleFunc("GET /api/v1/simulations/{id}", simulations.Get)
	mux.HandleFunc("DELETE /api/v1/simulations/{id}", simulations.Delete)
	mux.HandleFunc("PUT /api/v1/simulations/{id}/case", simulations.UpdateCase)
	mux.HandleFunc("GET /api/v1/simulations/{id}/case-versions", simulations.CaseVersions)
	mux.HandleFunc("POST /api/v1/simulations/{id}/jobs", jobs.Submit)
	mux.HandleFunc("POST /api/v1/simulations/{id}/run-sequence", jobs.RunSequence)

	mux.HandleFunc("GET /api/v1/jobs", jobs.List)
	mux.HandleFunc("GET /api/v1/jobs/{id}", jobs.Get)
	mux.HandleFunc("GET /api/v1/jobs/{id}/events", jobs.Events)
	mux.HandleFunc("POST /api/v1/jobs/{id}/pause", jobs.Pause)
	mux.HandleFunc("POST /api/v1/jobs/{id}/resume", jobs.Resume)
	mux.HandleFunc("POST /api/v1/jobs/{id}/cancel", jobs.Cancel)
	mux.HandleFunc("POST /api/v1/jobs/{id}/restart", jobs.Restart)
	mux.HandleFunc("POST /api/v1/jobs/{id}/watch", jobs.Watch)

	mux.HandleFunc("GET /api/v1/plugins", plugins.List)
	mux.HandleFunc("POST /api/v1/plugins", plugins.Install)
	mux.HandleFunc("POST /api/v1/plugins/{id}/enable", plugins.Enable)
	mux.HandleFunc("POST /api/v1/plugins/{id}/disable", plugins.Disable)
	mux.HandleFunc("DELETE /api/v1/plugins/{id}", plugins.Uninstall)

	mux.HandleFunc("GET /api/v1/parameter-sweeps", sweeps.List)
	mux.HandleFunc("POST /api/v1/parameter-sweeps", sweeps.Create)
	mux.HandleFunc("GET /api/v1/parameter-sweeps/{id}", sweeps.Get)
	mux.HandleFunc("POST /api/v1/parameter-sweeps/{id}/run", sweeps.Run)

	mux.HandleFunc("GET /api/v1/industry-packages", industry.List)
	mux.HandleFunc("POST /api/v1/industry-packages/{id}/kpis", industry.Evaluate)
	mux.HandleFunc("GET /api/v1/industry-packages/{id}/report-template", industry.ReportTemplate)
	mux.HandleFunc("GET /api/v1/industry-packages/{id}/case-template", industry.CaseTemplate)
	mux.HandleFunc("POST /api/v1/industry-packages/{id}/run", industryRun.Run)
	mux.HandleFunc("POST /api/v1/industry-packages/{id}/benchmark-check", industry.CheckBenchmarks)

	if deps.Web != nil {
		mux.Handle("/", deps.Web)
	}
}
