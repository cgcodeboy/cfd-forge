package middleware

import (
	"bytes"
	"log/slog"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"

	"github.com/cgcodeboy/cfd-forge/internal/domain/tenant"
)

func TestRequestIDUsesProvidedValue(t *testing.T) {
	var seen string
	handler := RequestID(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		seen = RequestIDFrom(r.Context())
	}))
	request := httptest.NewRequest(http.MethodGet, "/", nil)
	request.Header.Set("X-Request-ID", "req-fixed")
	recorder := httptest.NewRecorder()
	handler.ServeHTTP(recorder, request)
	if seen != "req-fixed" || recorder.Header().Get("X-Request-ID") != "req-fixed" {
		t.Fatalf("seen=%q header=%q", seen, recorder.Header().Get("X-Request-ID"))
	}
}

func TestRequestIDGeneratesValue(t *testing.T) {
	var seen string
	handler := RequestID(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		seen = RequestIDFrom(r.Context())
	}))
	recorder := httptest.NewRecorder()
	handler.ServeHTTP(recorder, httptest.NewRequest(http.MethodGet, "/", nil))
	if !strings.HasPrefix(seen, "req_") || recorder.Header().Get("X-Request-ID") != seen {
		t.Fatalf("unexpected generated request id: %q", seen)
	}
}

func TestTenantDefaultAndHeader(t *testing.T) {
	var seen string
	handler := Tenant(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		seen = TenantFrom(r.Context())
	}))
	recorder := httptest.NewRecorder()
	handler.ServeHTTP(recorder, httptest.NewRequest(http.MethodGet, "/", nil))
	if seen != tenant.DefaultID {
		t.Fatalf("default tenant = %q", seen)
	}
	request := httptest.NewRequest(http.MethodGet, "/", nil)
	request.Header.Set(tenant.Header, " t-ht ")
	handler.ServeHTTP(recorder, request)
	if seen != "t-ht" {
		t.Fatalf("header tenant = %q", seen)
	}
}

func TestCORSOptions(t *testing.T) {
	called := false
	handler := CORS(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) { called = true }))
	recorder := httptest.NewRecorder()
	handler.ServeHTTP(recorder, httptest.NewRequest(http.MethodOptions, "/", nil))
	if called {
		t.Fatal("OPTIONS should short-circuit")
	}
	if recorder.Code != http.StatusNoContent || recorder.Header().Get("Access-Control-Allow-Origin") != "*" {
		t.Fatalf("unexpected CORS response: %d %v", recorder.Code, recorder.Header())
	}
}

func TestRecoverPanic(t *testing.T) {
	logger := slog.New(slog.NewTextHandler(&bytes.Buffer{}, nil))
	handler := Recover(logger)(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		panic("boom")
	}))
	recorder := httptest.NewRecorder()
	handler.ServeHTTP(recorder, httptest.NewRequest(http.MethodGet, "/", nil))
	if recorder.Code != http.StatusInternalServerError || !strings.Contains(recorder.Body.String(), "E_INTERNAL") {
		t.Fatalf("unexpected recover response: %d %s", recorder.Code, recorder.Body.String())
	}
}

func TestLoggingAndFlush(t *testing.T) {
	var buffer bytes.Buffer
	logger := slog.New(slog.NewTextHandler(&buffer, nil))
	handler := Logging(logger)(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.WriteHeader(http.StatusCreated)
		w.Write([]byte("ok"))
		if flusher, ok := w.(http.Flusher); ok {
			flusher.Flush()
		}
	}))
	recorder := httptest.NewRecorder()
	handler.ServeHTTP(recorder, httptest.NewRequest(http.MethodPost, "/x", nil))
	if recorder.Code != http.StatusCreated || !strings.Contains(buffer.String(), "status=201") {
		t.Fatalf("unexpected logging response: %d log=%s", recorder.Code, buffer.String())
	}
}
