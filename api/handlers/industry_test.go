package handlers

import (
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"

	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
)

func TestIndustryHandlers(t *testing.T) {
	handler := NewIndustryHandler(industry.DefaultRegistry())
	recorder := httptest.NewRecorder()
	handler.List(recorder, httptest.NewRequest(http.MethodGet, "/api/v1/industry-packages", nil))
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "external_aero") {
		t.Fatalf("list = %d %s", recorder.Code, recorder.Body.String())
	}

	recorder = httptest.NewRecorder()
	request := httptest.NewRequest(http.MethodGet, "/api/v1/industry-packages/external_aero/case-template", nil)
	request.SetPathValue("id", "external_aero")
	handler.CaseTemplate(recorder, request)
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "simple") {
		t.Fatalf("case template = %d %s", recorder.Code, recorder.Body.String())
	}

	recorder = httptest.NewRecorder()
	request = httptest.NewRequest(http.MethodGet, "/api/v1/industry-packages/missing/case-template", nil)
	request.SetPathValue("id", "missing")
	handler.CaseTemplate(recorder, request)
	if recorder.Code != http.StatusNotFound {
		t.Fatalf("missing case template = %d", recorder.Code)
	}

	recorder = httptest.NewRecorder()
	request = httptest.NewRequest(http.MethodGet, "/api/v1/industry-packages/external_aero/report-template", nil)
	request.SetPathValue("id", "external_aero")
	handler.ReportTemplate(recorder, request)
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), "行业报告模板") {
		t.Fatalf("report = %d %s", recorder.Code, recorder.Body.String())
	}

	recorder = httptest.NewRecorder()
	request = httptest.NewRequest(http.MethodPost, "/api/v1/industry-packages/external_aero/kpis", strings.NewReader(`{"drag":2,"dynamic_pressure":1,"reference_area":1}`))
	request.SetPathValue("id", "external_aero")
	handler.Evaluate(recorder, request)
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), `"cd":2`) {
		t.Fatalf("kpi = %d %s", recorder.Code, recorder.Body.String())
	}
}

func TestIndustryBenchmarkCheck(t *testing.T) {
	handler := NewIndustryHandler(industry.DefaultRegistry())
	recorder := httptest.NewRecorder()
	request := httptest.NewRequest(http.MethodPost, "/api/v1/industry-packages/external_aero/benchmark-check",
		strings.NewReader(`{"kpis":{"cd":0.28}}`))
	request.SetPathValue("id", "external_aero")
	handler.CheckBenchmarks(recorder, request)
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), `"passed":true`) {
		t.Fatalf("benchmark check = %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	request = httptest.NewRequest(http.MethodPost, "/api/v1/industry-packages/external_aero/benchmark-check",
		strings.NewReader(`{"kpis":{"cd":0.5}}`))
	request.SetPathValue("id", "external_aero")
	handler.CheckBenchmarks(recorder, request)
	if !strings.Contains(recorder.Body.String(), `"passed":false`) {
		t.Fatalf("benchmark fail = %s", recorder.Body.String())
	}
}
