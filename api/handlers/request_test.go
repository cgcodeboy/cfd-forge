package handlers

import (
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
)

type requestFixture struct {
	Name string `json:"name"`
}

func TestDecodeJSON(t *testing.T) {
	valid := httptest.NewRequest(http.MethodPost, "/", strings.NewReader(`{"name":"x"}`))
	recorder := httptest.NewRecorder()
	var target requestFixture
	if !decodeJSON(recorder, valid, &target) || target.Name != "x" {
		t.Fatalf("valid decode failed: %+v", target)
	}
	unknown := httptest.NewRequest(http.MethodPost, "/", strings.NewReader(`{"unknown":1}`))
	recorder = httptest.NewRecorder()
	if decodeJSON(recorder, unknown, &target) || recorder.Code != http.StatusBadRequest {
		t.Fatalf("unknown field should fail: %d", recorder.Code)
	}
	trailing := httptest.NewRequest(http.MethodPost, "/", strings.NewReader(`{"name":"x"}{"name":"y"}`))
	recorder = httptest.NewRecorder()
	if decodeJSON(recorder, trailing, &target) || recorder.Code != http.StatusBadRequest {
		t.Fatalf("trailing object should fail: %d", recorder.Code)
	}
}

func TestDecodeOptionalJSON(t *testing.T) {
	empty := httptest.NewRequest(http.MethodPost, "/", nil)
	recorder := httptest.NewRecorder()
	var target requestFixture
	if !decodeOptionalJSON(recorder, empty, &target) {
		t.Fatal("empty body should be accepted")
	}
	valid := httptest.NewRequest(http.MethodPost, "/", strings.NewReader(`{"name":"x"}`))
	recorder = httptest.NewRecorder()
	if !decodeOptionalJSON(recorder, valid, &target) || target.Name != "x" {
		t.Fatal("optional decode failed")
	}
}
