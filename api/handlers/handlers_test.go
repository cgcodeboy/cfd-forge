package handlers

import (
	"context"
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"

	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	sweepapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
	pluginapp "github.com/cgcodeboy/cfd-forge/internal/application/plugin"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/testutil"
)

type handlerFixture struct {
	simulations *simapp.Service
	jobs        *jobapp.Service
	sweeps      *sweepapp.Service
	plugins     *pluginapp.Service
}

func newHandlerFixture(t *testing.T) handlerFixture {
	t.Helper()
	repos, uow := testutil.OpenDB(t)
	return handlerFixture{
		simulations: simapp.New(repos, uow),
		jobs:        jobapp.New(repos, uow),
		sweeps:      sweepapp.New(repos, uow),
		plugins:     pluginapp.New(repos, uow),
	}
}

func requestWithPath(method, path, body string, pathValues map[string]string) *http.Request {
	request := httptest.NewRequest(method, path, strings.NewReader(body))
	for key, value := range pathValues {
		request.SetPathValue(key, value)
	}
	return request
}

func decodeHandlerBody(t *testing.T, recorder *httptest.ResponseRecorder, target any) {
	t.Helper()
	if err := json.Unmarshal(recorder.Body.Bytes(), target); err != nil {
		t.Fatalf("decode body %s: %v", recorder.Body.String(), err)
	}
}

func TestSimulationHandlerCRUD(t *testing.T) {
	fixture := newHandlerFixture(t)
	handler := NewSimulationHandler(fixture.simulations)

	recorder := httptest.NewRecorder()
	handler.Create(recorder, requestWithPath(http.MethodPost, "/", `{"name":"wing","pack":"外流气动","mesh":"m","cores":2,"backend":"CPU"}`, nil))
	if recorder.Code != http.StatusCreated {
		t.Fatalf("create = %d %s", recorder.Code, recorder.Body.String())
	}
	var created struct {
		ID string `json:"id"`
	}
	decodeHandlerBody(t, recorder, &created)

	recorder = httptest.NewRecorder()
	handler.Get(recorder, requestWithPath(http.MethodGet, "/", "", map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusOK {
		t.Fatalf("get = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.List(recorder, httptest.NewRequest(http.MethodGet, "/", nil))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), created.ID) {
		t.Fatalf("list = %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	handler.UpdateCase(recorder, requestWithPath(http.MethodPut, "/", `{"material":"water","solver":{"mode":"projection"}}`, map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "projection") {
		t.Fatalf("update case = %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	handler.Delete(recorder, requestWithPath(http.MethodDelete, "/", "", map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusNoContent {
		t.Fatalf("delete = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.Create(recorder, requestWithPath(http.MethodPost, "/", `{"unknown":1}`, nil))
	if recorder.Code != http.StatusBadRequest {
		t.Fatalf("invalid create = %d", recorder.Code)
	}
}

func TestJobHandlerLifecycleAndEvents(t *testing.T) {
	fixture := newHandlerFixture(t)
	simulation, err := fixture.simulations.Create(context.Background(), "t-aero", simapp.CreateInput{
		Name: "wing", Pack: "外流气动", Mesh: "m", Cores: 2, Backend: "CPU",
	})
	if err != nil {
		t.Fatal(err)
	}
	handler := NewJobHandler(fixture.jobs)
	recorder := httptest.NewRecorder()
	handler.Submit(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": simulation.ID}))
	if recorder.Code != http.StatusCreated {
		t.Fatalf("submit = %d %s", recorder.Code, recorder.Body.String())
	}
	var created struct {
		ID string `json:"id"`
	}
	decodeHandlerBody(t, recorder, &created)

	recorder = httptest.NewRecorder()
	handler.List(recorder, httptest.NewRequest(http.MethodGet, "/?status=RUNNING&limit=1", nil))
	if recorder.Code != http.StatusOK {
		t.Fatalf("list running = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.List(recorder, httptest.NewRequest(http.MethodGet, "/?status=BOGUS", nil))
	if recorder.Code != http.StatusBadRequest {
		t.Fatalf("invalid status = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.Pause(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusConflict {
		t.Fatalf("pause queued = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.Cancel(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusOK {
		t.Fatalf("cancel = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.Events(recorder, requestWithPath(http.MethodGet, "/", "", map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "event: done") {
		t.Fatalf("events = %d %s", recorder.Code, recorder.Body.String())
	}
}

func TestPluginHandlerLifecycle(t *testing.T) {
	fixture := newHandlerFixture(t)
	handler := NewPluginHandler(fixture.plugins)
	recorder := httptest.NewRecorder()
	handler.Install(recorder, requestWithPath(http.MethodPost, "/", `{"id":"L4-H","name":"h","version":"1","layer":"L4","abi":"1.2"}`, nil))
	if recorder.Code != http.StatusCreated {
		t.Fatalf("install = %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	handler.List(recorder, httptest.NewRequest(http.MethodGet, "/", nil))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "L4-H") {
		t.Fatalf("list = %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	handler.Disable(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": "L4-H"}))
	if recorder.Code != http.StatusOK {
		t.Fatalf("disable = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.Enable(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": "L4-H"}))
	if recorder.Code != http.StatusOK {
		t.Fatalf("enable = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.Uninstall(recorder, requestWithPath(http.MethodDelete, "/", "", map[string]string{"id": "L4-H"}))
	if recorder.Code != http.StatusNoContent {
		t.Fatalf("uninstall = %d", recorder.Code)
	}
}

func TestSweepHandlerLifecycle(t *testing.T) {
	fixture := newHandlerFixture(t)
	simulation, err := fixture.simulations.Create(context.Background(), "t-aero", simapp.CreateInput{
		Name: "wing", Pack: "外流气动", Mesh: "m", Cores: 2, Backend: "CPU",
	})
	if err != nil {
		t.Fatal(err)
	}
	handler := NewParameterSweepHandler(fixture.sweeps)
	body := `{"simulation_id":"` + simulation.ID + `","name":"aoa","parameter":"aoa","values":["0","1"]}`
	recorder := httptest.NewRecorder()
	handler.Create(recorder, requestWithPath(http.MethodPost, "/", body, nil))
	if recorder.Code != http.StatusCreated {
		t.Fatalf("create = %d %s", recorder.Code, recorder.Body.String())
	}
	var created struct {
		ID string `json:"id"`
	}
	decodeHandlerBody(t, recorder, &created)
	recorder = httptest.NewRecorder()
	handler.Run(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "RUNNING") {
		t.Fatalf("run = %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	handler.Get(recorder, requestWithPath(http.MethodGet, "/", "", map[string]string{"id": created.ID}))
	if recorder.Code != http.StatusOK {
		t.Fatalf("get = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	handler.List(recorder, httptest.NewRequest(http.MethodGet, "/", nil))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), created.ID) {
		t.Fatalf("list = %d %s", recorder.Code, recorder.Body.String())
	}
}

func TestHandlerErrorPaths(t *testing.T) {
	fixture := newHandlerFixture(t)
	simulation, err := fixture.simulations.Create(context.Background(), "t-aero", simapp.CreateInput{
		Name: "wing", Pack: "外流气动", Mesh: "m", Cores: 2, Backend: "CPU",
	})
	if err != nil {
		t.Fatal(err)
	}
	simulations := NewSimulationHandler(fixture.simulations)
	jobs := NewJobHandler(fixture.jobs)
	plugins := NewPluginHandler(fixture.plugins)
	sweeps := NewParameterSweepHandler(fixture.sweeps)

	recorder := httptest.NewRecorder()
	simulations.Get(recorder, requestWithPath(http.MethodGet, "/", "", map[string]string{"id": "missing"}))
	if recorder.Code != http.StatusNotFound {
		t.Fatalf("missing simulation = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	jobs.Submit(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": "missing"}))
	if recorder.Code != http.StatusNotFound {
		t.Fatalf("submit missing simulation = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	jobs.Events(recorder, requestWithPath(http.MethodGet, "/", "", map[string]string{"id": "missing"}))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "event: error") {
		t.Fatalf("events missing job = %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	plugins.Install(recorder, requestWithPath(http.MethodPost, "/", `{"id":"L4-E","name":"e","version":"1","layer":"L4","abi":"1.2"}`, nil))
	if recorder.Code != http.StatusCreated {
		t.Fatalf("install = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	plugins.Install(recorder, requestWithPath(http.MethodPost, "/", `{"id":"L4-E","name":"e","version":"1","layer":"L4","abi":"1.2"}`, nil))
	if recorder.Code != http.StatusConflict {
		t.Fatalf("duplicate plugin = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	plugins.Enable(recorder, requestWithPath(http.MethodPost, "/", "", map[string]string{"id": "missing"}))
	if recorder.Code != http.StatusNotFound {
		t.Fatalf("enable missing plugin = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	sweeps.Create(recorder, requestWithPath(http.MethodPost, "/", `{"simulation_id":"missing","name":"n","parameter":"p","values":["1"]}`, nil))
	if recorder.Code != http.StatusNotFound {
		t.Fatalf("sweep missing simulation = %d", recorder.Code)
	}
	recorder = httptest.NewRecorder()
	sweeps.Create(recorder, requestWithPath(http.MethodPost, "/", `{"bad":1}`, nil))
	if recorder.Code != http.StatusBadRequest {
		t.Fatalf("invalid sweep JSON = %d", recorder.Code)
	}
	_ = simulation
}

func TestJobHandlerRunSequence(t *testing.T) {
	fixture := newHandlerFixture(t)
	simulation, err := fixture.simulations.Create(context.Background(), "t-aero", simapp.CreateInput{
		Name: "seq", Pack: "外流气动", Mesh: "m", Cores: 2, Backend: "CPU",
	})
	if err != nil {
		t.Fatal(err)
	}
	handler := NewJobHandler(fixture.jobs)
	recorder := httptest.NewRecorder()
	request := requestWithPath(http.MethodPost, "/", `{"steps":[{"mode":"projection"},{"mode":"energy"}]}`,
		map[string]string{"id": simulation.ID})
	handler.RunSequence(recorder, request)
	if recorder.Code != http.StatusCreated {
		t.Fatalf("run sequence = %d %s", recorder.Code, recorder.Body.String())
	}
	var jobs []struct {
		Mode      string `json:"mode"`
		DependsOn string `json:"depends_on"`
	}
	decodeHandlerBody(t, recorder, &jobs)
	if len(jobs) != 2 || jobs[0].Mode != "projection" || jobs[1].Mode != "energy" {
		t.Fatalf("unexpected sequence: %+v", jobs)
	}
	if jobs[0].DependsOn != "" || jobs[1].DependsOn == "" {
		t.Fatalf("sequence dependency = %+v", jobs)
	}
}
