package response

import (
	"errors"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	domainsweep "github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

func TestJSONAndError(t *testing.T) {
	recorder := httptest.NewRecorder()
	JSON(recorder, http.StatusOK, map[string]string{"ok": "yes"})
	if recorder.Code != http.StatusOK || !strings.Contains(recorder.Body.String(), `"ok":"yes"`) {
		t.Fatalf("unexpected json: %d %s", recorder.Code, recorder.Body.String())
	}
	recorder = httptest.NewRecorder()
	Error(recorder, http.StatusBadRequest, "E_X", "bad")
	if !strings.Contains(recorder.Body.String(), "E_X") {
		t.Fatalf("unexpected error body: %s", recorder.Body.String())
	}
}

func TestFromErrorMappings(t *testing.T) {
	cases := []struct {
		err    error
		status int
		code   string
	}{
		{domainsimulation.ErrNotFound, http.StatusNotFound, "E_NOT_FOUND"},
		{domainjob.ErrNotFound, http.StatusNotFound, "E_NOT_FOUND"},
		{domainsweep.ErrNotFound, http.StatusNotFound, "E_NOT_FOUND"},
		{domainplugin.ErrNotFound, http.StatusNotFound, "E_NOT_FOUND"},
		{domainsimulation.ErrActiveJobs, http.StatusConflict, "E_ACTIVE_JOBS"},
		{domainsimulation.ErrNameRequired, http.StatusBadRequest, "E_INVALID"},
		{domainsweep.ErrNoValues, http.StatusBadRequest, "E_INVALID"},
		{domainplugin.ErrABIMismatch, http.StatusUnprocessableEntity, "E_PLUGIN_ABI"},
		{domainjob.ErrInvalidTransition, http.StatusConflict, "E_CONFLICT"},
		{domainjob.ErrInvalidTolerance, http.StatusBadRequest, "E_INVALID"},
		{domainjob.ErrInvalidMode, http.StatusBadRequest, "E_INVALID"},
		{domainjob.ErrConflict, http.StatusConflict, "E_CONFLICT"},
		{errors.New("unknown"), http.StatusInternalServerError, "E_INTERNAL"},
	}
	for _, tc := range cases {
		recorder := httptest.NewRecorder()
		FromError(recorder, tc.err)
		if recorder.Code != tc.status || !strings.Contains(recorder.Body.String(), tc.code) {
			t.Fatalf("err=%v got %d %s", tc.err, recorder.Code, recorder.Body.String())
		}
	}
}
