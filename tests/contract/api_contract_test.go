package contract_test

import (
	"bytes"
	"encoding/json"
	"io"
	"log/slog"
	"net/http"
	"net/http/httptest"
	"testing"

	"github.com/cgcodeboy/cfd-forge/api"
	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	sweepapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
	pluginapp "github.com/cgcodeboy/cfd-forge/internal/application/plugin"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
	"github.com/cgcodeboy/cfd-forge/internal/testutil"
	"github.com/cgcodeboy/cfd-forge/web"
)

type apiFixture struct {
	handler http.Handler
}

func newAPIFixture(t *testing.T) apiFixture {
	t.Helper()
	repos, uow := testutil.OpenDB(t)
	server := api.New("127.0.0.1:0", api.Dependencies{
		Simulations: simapp.New(repos, uow),
		Jobs:        jobapp.New(repos, uow),
		Sweeps:      sweepapp.New(repos, uow),
		Plugins:     pluginapp.New(repos, uow),
		Industry:    industry.DefaultRegistry(),
		Web:         web.Handler(),
	}, slog.New(slog.NewTextHandler(io.Discard, nil)))
	return apiFixture{handler: server.Handler()}
}

func (f apiFixture) request(t *testing.T, tenant, method, path string, body any) *httptest.ResponseRecorder {
	t.Helper()
	var reader io.Reader
	if body != nil {
		encoded, err := json.Marshal(body)
		if err != nil {
			t.Fatal(err)
		}
		reader = bytes.NewReader(encoded)
	}
	request := httptest.NewRequest(method, path, reader)
	if tenant != "" {
		request.Header.Set("X-Tenant-ID", tenant)
	}
	recorder := httptest.NewRecorder()
	f.handler.ServeHTTP(recorder, request)
	return recorder
}

func decode[T any](t *testing.T, recorder *httptest.ResponseRecorder) T {
	t.Helper()
	var value T
	if err := json.Unmarshal(recorder.Body.Bytes(), &value); err != nil {
		t.Fatalf("decode %s: %v", recorder.Body.String(), err)
	}
	return value
}

func createSimulation(t *testing.T, fixture apiFixture, tenant string, caseSpec any) string {
	t.Helper()
	body := map[string]any{"name": "contract", "pack": "外流气动", "mesh": "1M", "cores": 4, "backend": "CPU"}
	if caseSpec != nil {
		body["case"] = caseSpec
	}
	response := fixture.request(t, tenant, http.MethodPost, "/api/v1/simulations", body)
	if response.Code != http.StatusCreated {
		t.Fatalf("create simulation = %d %s", response.Code, response.Body.String())
	}
	return decode[struct {
		ID string `json:"id"`
	}](t, response).ID
}

func TestTenantIsolationIsEnforcedAtEveryAggregate(t *testing.T) {
	fixture := newAPIFixture(t)
	simulationID := createSimulation(t, fixture, "t-a", nil)

	if got := fixture.request(t, "t-b", http.MethodGet, "/api/v1/simulations/"+simulationID, nil); got.Code != http.StatusNotFound {
		t.Fatalf("cross-tenant simulation get = %d", got.Code)
	}
	if got := fixture.request(t, "t-b", http.MethodDelete, "/api/v1/simulations/"+simulationID, nil); got.Code != http.StatusNotFound {
		t.Fatalf("cross-tenant simulation delete = %d", got.Code)
	}
	list := decode[[]map[string]any](t, fixture.request(t, "t-b", http.MethodGet, "/api/v1/simulations", nil))
	if len(list) != 0 {
		t.Fatalf("cross-tenant list leaked %d simulations", len(list))
	}

	submitted := fixture.request(t, "t-a", http.MethodPost, "/api/v1/simulations/"+simulationID+"/jobs", nil)
	if submitted.Code != http.StatusCreated {
		t.Fatalf("submit = %d %s", submitted.Code, submitted.Body.String())
	}
	jobID := decode[struct {
		ID string `json:"id"`
	}](t, submitted).ID
	if got := fixture.request(t, "t-b", http.MethodGet, "/api/v1/jobs/"+jobID, nil); got.Code != http.StatusNotFound {
		t.Fatalf("cross-tenant job get = %d", got.Code)
	}
	if got := fixture.request(t, "t-b", http.MethodPost, "/api/v1/jobs/"+jobID+"/cancel", nil); got.Code != http.StatusNotFound {
		t.Fatalf("cross-tenant job cancel = %d", got.Code)
	}
}

func TestSolverControlsAreValidatedBeforeExecution(t *testing.T) {
	fixture := newAPIFixture(t)
	cases := []struct {
		name string
		body map[string]any
	}{
		{"tolerance above one", map[string]any{"tolerance": 2.0}},
		{"unknown mode", map[string]any{"mode": "not-a-real-mode"}},
		{"too many iterations", map[string]any{"max_iterations": 10001}},
	}
	for _, tc := range cases {
		t.Run(tc.name, func(t *testing.T) {
			id := createSimulation(t, fixture, "t-a", map[string]any{
				"mesh": "1M", "material": "air", "solver": tc.body,
			})
			submitted := fixture.request(t, "t-a", http.MethodPost, "/api/v1/simulations/"+id+"/jobs", nil)
			if submitted.Code != http.StatusBadRequest {
				t.Fatalf("invalid solver controls must be 400, got %d body=%s", submitted.Code, submitted.Body.String())
			}
			if code := decode[struct {
				Error struct {
					Code string `json:"code"`
				} `json:"error"`
			}](t, submitted).Error.Code; code != "E_INVALID" {
				t.Fatalf("error code = %s", code)
			}
		})
	}
}

func TestPluginABIMismatchIsRejected(t *testing.T) {
	fixture := newAPIFixture(t)
	response := fixture.request(t, "t-a", http.MethodPost, "/api/v1/plugins", map[string]any{
		"id": "L4-BAD", "name": "bad", "version": "1", "layer": "L4", "abi": "9.9",
	})
	if response.Code != http.StatusUnprocessableEntity {
		t.Fatalf("ABI mismatch = %d body=%s", response.Code, response.Body.String())
	}
}

func TestSweepCreatesExactlyOneJobPerDesignPoint(t *testing.T) {
	fixture := newAPIFixture(t)
	simulationID := createSimulation(t, fixture, "t-a", nil)
	created := fixture.request(t, "t-a", http.MethodPost, "/api/v1/parameter-sweeps", map[string]any{
		"simulation_id": simulationID, "name": "aoa", "parameter": "aoa", "values": []string{"-2", "0", "2"},
	})
	if created.Code != http.StatusCreated {
		t.Fatalf("create sweep = %d %s", created.Code, created.Body.String())
	}
	sweepID := decode[struct {
		ID string `json:"id"`
	}](t, created).ID
	run := fixture.request(t, "t-a", http.MethodPost, "/api/v1/parameter-sweeps/"+sweepID+"/run", nil)
	if run.Code != http.StatusOK {
		t.Fatalf("run sweep = %d %s", run.Code, run.Body.String())
	}
	jobs := decode[[]map[string]any](t, fixture.request(t, "t-a", http.MethodGet, "/api/v1/jobs?simulation_id="+simulationID, nil))
	if len(jobs) != 3 {
		t.Fatalf("design points produced %d jobs, want 3", len(jobs))
	}
	for _, j := range jobs {
		if j["status"] != "QUEUED" {
			t.Fatalf("design point not queued: %+v", j)
		}
	}
	second := fixture.request(t, "t-a", http.MethodPost, "/api/v1/parameter-sweeps/"+sweepID+"/run", nil)
	if second.Code != http.StatusConflict {
		t.Fatalf("second sweep run = %d", second.Code)
	}
}

func TestRestartRequiresTerminalJob(t *testing.T) {
	fixture := newAPIFixture(t)
	simulationID := createSimulation(t, fixture, "t-a", nil)
	submitted := fixture.request(t, "t-a", http.MethodPost, "/api/v1/simulations/"+simulationID+"/jobs", nil)
	jobID := decode[struct {
		ID string `json:"id"`
	}](t, submitted).ID
	if restart := fixture.request(t, "t-a", http.MethodPost, "/api/v1/jobs/"+jobID+"/restart", nil); restart.Code != http.StatusConflict {
		t.Fatalf("restart queued job = %d body=%s", restart.Code, restart.Body.String())
	}
	if cancel := fixture.request(t, "t-a", http.MethodPost, "/api/v1/jobs/"+jobID+"/cancel", nil); cancel.Code != http.StatusOK {
		t.Fatalf("cancel = %d", cancel.Code)
	}
	restart := fixture.request(t, "t-a", http.MethodPost, "/api/v1/jobs/"+jobID+"/restart", nil)
	if restart.Code != http.StatusCreated {
		t.Fatalf("restart terminal job = %d body=%s", restart.Code, restart.Body.String())
	}
	next := decode[struct {
		RestartOf string `json:"restart_of"`
	}](t, restart)
	if next.RestartOf != jobID {
		t.Fatalf("restart lineage = %q, want %q", next.RestartOf, jobID)
	}
}
