package dto

import (
	"testing"
	"time"

	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	"github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
	"github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

func TestSimulationResponseMappings(t *testing.T) {
	sim := &simulation.Simulation{
		ID: "sim", TenantID: "t", Name: "n", Pack: "p", Mesh: "m", Cores: 2, Backend: "CPU",
		Status: simulation.StatusReady, Version: 1, CreatedAt: time.Now(), UpdatedAt: time.Now(),
		Case: simulation.Case{Mesh: "m", Material: "air", Solver: simulation.SolverSpec{Mode: "simple", MaxIterations: 2, Tolerance: 1e-6, Scheme: "upwind"}},
	}
	response := NewSimulationResponse(sim)
	if response.Case.Material != "air" || response.Case.Solver.Mode != "simple" {
		t.Fatalf("unexpected case response: %+v", response.Case)
	}
	if len(NewSimulationResponses([]*simulation.Simulation{sim})) != 1 {
		t.Fatal("slice mapping failed")
	}
}

func TestJobAndPluginResponses(t *testing.T) {
	now := time.Now()
	job := &domainjob.Job{ID: "job", Status: domainjob.StatusSucceeded, CreatedAt: now, UpdatedAt: now, StartedAt: now, FinishedAt: now}
	response := NewJobResponse(job)
	if response.StartedAt == nil || response.FinishedAt == nil {
		t.Fatalf("times not mapped: %+v", response)
	}
	if len(NewJobResponses([]*domainjob.Job{job})) != 1 {
		t.Fatal("job slice mapping failed")
	}
	p := &plugin.Plugin{ID: "p", Name: "n", Enabled: true}
	if NewPluginResponse(p).ID != "p" || len(NewPluginResponses([]*plugin.Plugin{p})) != 1 {
		t.Fatal("plugin mapping failed")
	}
}

func TestSweepIndustryResponses(t *testing.T) {
	s := &parametersweep.ParameterSweep{ID: "s", Name: "n", Values: []string{"1"}}
	view := &jobapp.View{Sweep: s, Status: parametersweep.StatusRunning}
	if NewParameterSweepResponse(view).Status != "RUNNING" {
		t.Fatal("sweep status mapping failed")
	}
	if len(NewParameterSweepResponses([]*jobapp.View{view})) != 1 {
		t.Fatal("sweep slice mapping failed")
	}
	pkg := industry.Package{ID: "x", Name: "X", KPIs: []string{"cd"}}
	if NewIndustryPackageResponse(pkg).ID != "x" || len(NewIndustryPackageResponses([]industry.Package{pkg})) != 1 {
		t.Fatal("industry mapping failed")
	}
	if NewIndustryPackageResponse(pkg).KPIs[0] != "cd" {
		t.Fatal("industry KPI mapping failed")
	}
}
