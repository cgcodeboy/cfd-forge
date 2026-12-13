package api_test

import (
	"bytes"
	"context"
	"encoding/json"
	"io"
	"log/slog"
	"net/http"
	"net/http/httptest"
	"path/filepath"
	"strings"
	"testing"

	"github.com/cgcodeboy/cfd-forge/api"
	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	sweepapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
	pluginapp "github.com/cgcodeboy/cfd-forge/internal/application/plugin"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database/sqlite"
)

func TestSimulationAndJobHTTPFlow(t *testing.T) {
	ctx := context.Background()
	db, err := sqlite.Open("file:" + filepath.Join(t.TempDir(), "api.db") + "?_pragma=busy_timeout(5000)")
	if err != nil {
		t.Fatalf("open sqlite: %v", err)
	}
	defer db.Close()
	if err := database.Migrate(ctx, db, "sqlite"); err != nil {
		t.Fatalf("migrate: %v", err)
	}
	repos := database.NewRepositories(db)
	if err := database.SeedDemo(ctx, repos); err != nil {
		t.Fatalf("seed: %v", err)
	}
	uow := database.NewUnitOfWork(db)
	logger := slog.New(slog.NewTextHandler(io.Discard, nil))
	server := api.New("127.0.0.1:0", api.Dependencies{
		Simulations: simapp.New(repos, uow),
		Jobs:        jobapp.New(repos, uow),
		Sweeps:      sweepapp.New(repos, uow),
		Plugins:     pluginapp.New(repos, uow),
		Industry:    industry.DefaultRegistry(),
	}, logger)
	handler := server.Handler()

	health := doRequest(t, handler, http.MethodGet, "/healthz", nil)
	if health.Code != http.StatusOK {
		t.Fatalf("health status = %d", health.Code)
	}

	packages := doRequest(t, handler, http.MethodGet, "/api/v1/industry-packages", nil)
	if packages.Code != http.StatusOK {
		t.Fatalf("industry packages status = %d", packages.Code)
	}
	var industryPackages []map[string]any
	decodeBody(t, packages, &industryPackages)
	if len(industryPackages) != 5 {
		t.Fatalf("industry package count = %d", len(industryPackages))
	}
	kpi := doRequest(t, handler, http.MethodPost, "/api/v1/industry-packages/external_aero/kpis", map[string]any{
		"drag": 2.0, "lift": 4.0, "moment": 1.0,
		"dynamic_pressure": 1.0, "reference_area": 1.0, "chord": 0.5,
	})
	if kpi.Code != http.StatusOK {
		t.Fatalf("industry KPI status = %d body=%s", kpi.Code, kpi.Body.String())
	}
	var kpiBody struct {
		KPIs map[string]float64 `json:"kpis"`
	}
	decodeBody(t, kpi, &kpiBody)
	if kpiBody.KPIs["cd"] != 2.0 || kpiBody.KPIs["cl"] != 4.0 {
		t.Fatalf("unexpected aero KPIs: %+v", kpiBody.KPIs)
	}
	report := doRequest(t, handler, http.MethodGet, "/api/v1/industry-packages/external_aero/report-template", nil)
	if report.Code != http.StatusOK {
		t.Fatalf("industry report status = %d body=%s", report.Code, report.Body.String())
	}
	if !strings.Contains(report.Body.String(), "行业报告模板") {
		t.Fatalf("industry report body = %s", report.Body.String())
	}
	caseTemplate := doRequest(t, handler, http.MethodGet, "/api/v1/industry-packages/external_aero/case-template", nil)
	if caseTemplate.Code != http.StatusOK {
		t.Fatalf("industry case template status = %d body=%s", caseTemplate.Code, caseTemplate.Body.String())
	}
	if !strings.Contains(caseTemplate.Body.String(), `"mode":"simple"`) {
		t.Fatalf("industry case template body = %s", caseTemplate.Body.String())
	}
	industryRun := doRequest(t, handler, http.MethodPost, "/api/v1/industry-packages/external_aero/run", map[string]any{
		"mesh": "1M hex", "cores": 2, "backend": "CPU",
	})
	if industryRun.Code != http.StatusCreated {
		t.Fatalf("industry run status = %d body=%s", industryRun.Code, industryRun.Body.String())
	}
	var industryRunBody struct {
		PackageID  string `json:"package_id"`
		Simulation struct {
			ID string `json:"id"`
		} `json:"simulation"`
		Job struct {
			ID   string `json:"id"`
			Mode string `json:"mode"`
		} `json:"job"`
	}
	decodeBody(t, industryRun, &industryRunBody)
	if industryRunBody.PackageID != "external_aero" || industryRunBody.Job.Mode != "simple" {
		t.Fatalf("unexpected industry run: %+v", industryRunBody)
	}
	_ = doRequest(t, handler, http.MethodPost, "/api/v1/jobs/"+industryRunBody.Job.ID+"/cancel", nil)
	_ = doRequest(t, handler, http.MethodDelete, "/api/v1/simulations/"+industryRunBody.Simulation.ID, nil)

	presetCreated := doRequest(t, handler, http.MethodPost, "/api/v1/simulations", map[string]any{
		"name": "preset_test", "pack": "外流气动", "mesh": "0.1M hex", "cores": 8, "backend": "CPU",
	})
	if presetCreated.Code != http.StatusCreated {
		t.Fatalf("preset simulation status = %d body=%s", presetCreated.Code, presetCreated.Body.String())
	}
	var preset struct {
		ID   string `json:"id"`
		Case struct {
			Material string `json:"material"`
			Solver   struct {
				Mode string `json:"mode"`
			} `json:"solver"`
			Boundaries map[string]struct {
				Type string `json:"type"`
			} `json:"boundaries"`
		} `json:"case"`
	}
	decodeBody(t, presetCreated, &preset)
	if preset.Case.Material != "air" || preset.Case.Solver.Mode != "simple" || preset.Case.Boundaries["west"].Type != "inlet" {
		t.Fatalf("industry preset was not applied: %+v", preset.Case)
	}
	presetDeleted := doRequest(t, handler, http.MethodDelete, "/api/v1/simulations/"+preset.ID, nil)
	if presetDeleted.Code != http.StatusNoContent {
		t.Fatalf("delete preset simulation status = %d", presetDeleted.Code)
	}

	created := doRequest(t, handler, http.MethodPost, "/api/v1/simulations", map[string]any{
		"name": "api_test", "pack": "外流气动", "mesh": "0.1M hex", "cores": 8, "backend": "CPU",
		"case": map[string]any{
			"mesh": "0.1M hex", "material": "air",
			"boundaries": map[string]any{
				"west": map[string]any{"type": "inlet", "value": 1.0},
				"east": map[string]any{"type": "outlet", "value": 0.0},
			},
			"solver": map[string]any{"max_iterations": 120, "tolerance": 1e-7, "scheme": "upwind", "mode": "simple"},
		},
	})
	if created.Code != http.StatusCreated {
		t.Fatalf("create simulation status = %d body=%s", created.Code, created.Body.String())
	}
	var sim struct {
		ID   string `json:"id"`
		Case struct {
			Material string `json:"material"`
			Solver   struct {
				MaxIterations int `json:"max_iterations"`
			} `json:"solver"`
		} `json:"case"`
	}
	decodeBody(t, created, &sim)
	if sim.Case.Material != "air" || sim.Case.Solver.MaxIterations != 120 {
		t.Fatalf("case was not persisted: %+v", sim.Case)
	}
	updatedCase := doRequest(t, handler, http.MethodPut, "/api/v1/simulations/"+sim.ID+"/case", map[string]any{
		"mesh": "0.1M hex", "material": "air-updated",
		"boundaries": map[string]any{"west": map[string]any{"type": "inlet", "value": 2.0}},
		"solver":     map[string]any{"max_iterations": 130, "tolerance": 1e-8, "scheme": "upwind", "mode": "projection"},
	})
	if updatedCase.Code != http.StatusOK {
		t.Fatalf("update case status = %d body=%s", updatedCase.Code, updatedCase.Body.String())
	}
	var updatedSim struct {
		Case struct {
			Material string `json:"material"`
			Solver   struct {
				MaxIterations int     `json:"max_iterations"`
				Tolerance     float64 `json:"tolerance"`
				Mode          string  `json:"mode"`
			} `json:"solver"`
		} `json:"case"`
	}
	decodeBody(t, updatedCase, &updatedSim)
	if updatedSim.Case.Material != "air-updated" || updatedSim.Case.Solver.MaxIterations != 130 || updatedSim.Case.Solver.Mode != "projection" {
		t.Fatalf("updated case not returned: %+v", updatedSim.Case)
	}
	versions := doRequest(t, handler, http.MethodGet, "/api/v1/simulations/"+sim.ID+"/case-versions", nil)
	if versions.Code != http.StatusOK {
		t.Fatalf("case versions status = %d body=%s", versions.Code, versions.Body.String())
	}
	var versionList []struct {
		Version int `json:"version"`
		Case    struct {
			Material string `json:"material"`
		} `json:"case"`
	}
	decodeBody(t, versions, &versionList)
	if len(versionList) != 2 || versionList[1].Version != 2 || versionList[1].Case.Material != "air-updated" {
		t.Fatalf("unexpected case versions: %+v", versionList)
	}

	submitted := doRequest(t, handler, http.MethodPost, "/api/v1/simulations/"+sim.ID+"/jobs", map[string]any{})
	if submitted.Code != http.StatusCreated {
		t.Fatalf("submit job status = %d body=%s", submitted.Code, submitted.Body.String())
	}
	var createdJob struct {
		ID            string  `json:"id"`
		Status        string  `json:"status"`
		MaxIterations int     `json:"max_iterations"`
		Tolerance     float64 `json:"tolerance"`
		Mode          string  `json:"mode"`
	}
	decodeBody(t, submitted, &createdJob)
	if createdJob.Status != "QUEUED" {
		t.Fatalf("submitted job status = %s", createdJob.Status)
	}
	if createdJob.MaxIterations != 130 {
		t.Fatalf("job did not inherit case max_iterations: %d", createdJob.MaxIterations)
	}
	if createdJob.Tolerance != 1e-8 {
		t.Fatalf("job did not inherit case tolerance: %g", createdJob.Tolerance)
	}
	if createdJob.Mode != "projection" {
		t.Fatalf("job did not inherit case mode: %s", createdJob.Mode)
	}

	blocked := doRequest(t, handler, http.MethodDelete, "/api/v1/simulations/"+sim.ID, nil)
	if blocked.Code != http.StatusConflict {
		t.Fatalf("delete active simulation status = %d body=%s", blocked.Code, blocked.Body.String())
	}

	cancelled := doRequest(t, handler, http.MethodPost, "/api/v1/jobs/"+createdJob.ID+"/cancel", nil)
	if cancelled.Code != http.StatusOK {
		t.Fatalf("cancel job status = %d body=%s", cancelled.Code, cancelled.Body.String())
	}

	events := doRequest(t, handler, http.MethodGet, "/api/v1/jobs/"+createdJob.ID+"/events", nil)
	if events.Code != http.StatusOK {
		t.Fatalf("job events status = %d", events.Code)
	}
	if !strings.Contains(events.Body.String(), "event: done") {
		t.Fatalf("job events body = %s", events.Body.String())
	}
	watch := doRequest(t, handler, http.MethodPost, "/api/v1/jobs/"+createdJob.ID+"/watch?stop_below=2", nil)
	if watch.Code != http.StatusAccepted {
		t.Fatalf("job watch status = %d body=%s", watch.Code, watch.Body.String())
	}
	alertEvents := doRequest(t, handler, http.MethodGet, "/api/v1/jobs/"+createdJob.ID+"/events?alert_below=2", nil)
	if alertEvents.Code != http.StatusOK || !strings.Contains(alertEvents.Body.String(), "event: alert") {
		t.Fatalf("job alert events = %d %s", alertEvents.Code, alertEvents.Body.String())
	}

	deleted := doRequest(t, handler, http.MethodDelete, "/api/v1/simulations/"+sim.ID, nil)
	if deleted.Code != http.StatusNoContent {
		t.Fatalf("delete simulation status = %d body=%s", deleted.Code, deleted.Body.String())
	}

	installed := doRequest(t, handler, http.MethodPost, "/api/v1/plugins", map[string]any{
		"id": "L4-API", "name": "API test", "version": "0.1.0", "layer": "L4", "abi": "1.2", "signed": true,
	})
	if installed.Code != http.StatusCreated {
		t.Fatalf("install plugin status = %d body=%s", installed.Code, installed.Body.String())
	}
	duplicate := doRequest(t, handler, http.MethodPost, "/api/v1/plugins", map[string]any{
		"id": "L4-API", "name": "API test", "version": "0.1.0", "layer": "L4", "abi": "1.2", "signed": true,
	})
	if duplicate.Code != http.StatusConflict {
		t.Fatalf("duplicate plugin status = %d body=%s", duplicate.Code, duplicate.Body.String())
	}
}

func doRequest(t *testing.T, handler http.Handler, method, path string, body any) *httptest.ResponseRecorder {
	t.Helper()
	var reader io.Reader
	if body != nil {
		encoded, err := json.Marshal(body)
		if err != nil {
			t.Fatalf("encode body: %v", err)
		}
		reader = bytes.NewReader(encoded)
	}
	req := httptest.NewRequest(method, path, reader)
	if body != nil {
		req.Header.Set("Content-Type", "application/json")
	}
	rec := httptest.NewRecorder()
	handler.ServeHTTP(rec, req)
	return rec
}

func decodeBody(t *testing.T, rec *httptest.ResponseRecorder, target any) {
	t.Helper()
	if err := json.NewDecoder(rec.Body).Decode(target); err != nil {
		t.Fatalf("decode response: %v", err)
	}
}
