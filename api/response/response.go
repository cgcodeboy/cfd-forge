// Package response writes JSON envelopes and maps domain errors to HTTP.
package response

import (
	"encoding/json"
	"errors"
	"log/slog"
	"net/http"

	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	domainsweep "github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

// ErrorBody is the error envelope returned by every failing endpoint.
type ErrorBody struct {
	Error ErrorDetail `json:"error"`
}

// ErrorDetail identifies a stable API error.
type ErrorDetail struct {
	Code    string `json:"code"`
	Message string `json:"message"`
}

// JSON writes a JSON response.
func JSON(w http.ResponseWriter, status int, value any) {
	w.Header().Set("Content-Type", "application/json; charset=utf-8")
	w.WriteHeader(status)
	if value == nil {
		return
	}
	if err := json.NewEncoder(w).Encode(value); err != nil {
		slog.Error("write json response", "error", err)
	}
}

// Error writes an error envelope.
func Error(w http.ResponseWriter, status int, code, message string) {
	JSON(w, status, ErrorBody{Error: ErrorDetail{Code: code, Message: message}})
}

// FromError maps known domain errors to HTTP status and stable error codes.
func FromError(w http.ResponseWriter, err error) {
	switch {
	case errors.Is(err, domainsimulation.ErrNotFound),
		errors.Is(err, domainjob.ErrNotFound),
		errors.Is(err, domainsweep.ErrNotFound),
		errors.Is(err, domainplugin.ErrNotFound):
		Error(w, http.StatusNotFound, "E_NOT_FOUND", err.Error())

	case errors.Is(err, domainsimulation.ErrActiveJobs):
		Error(w, http.StatusConflict, "E_ACTIVE_JOBS", err.Error())

	case errors.Is(err, domainsimulation.ErrNameRequired),
		errors.Is(err, domainsimulation.ErrPackRequired),
		errors.Is(err, domainsimulation.ErrInvalidCores),
		errors.Is(err, domainsimulation.ErrInvalidBackend),
		errors.Is(err, domainsweep.ErrNameRequired),
		errors.Is(err, domainsweep.ErrNoValues),
		errors.Is(err, domainplugin.ErrIDRequired),
		errors.Is(err, domainplugin.ErrNameRequired),
		errors.Is(err, domainjob.ErrInvalidIterations),
		errors.Is(err, domainjob.ErrInvalidTolerance),
		errors.Is(err, domainjob.ErrInvalidMode),
		errors.Is(err, jobapp.ErrEmptySequence):
		Error(w, http.StatusBadRequest, "E_INVALID", err.Error())

	case errors.Is(err, domainjob.ErrInvalidTransition),
		errors.Is(err, domainjob.ErrConflict),
		errors.Is(err, domainsweep.ErrAlreadyActive),
		errors.Is(err, domainsweep.ErrAlreadyDone),
		errors.Is(err, domainplugin.ErrAlreadyExists):
		Error(w, http.StatusConflict, "E_CONFLICT", err.Error())

	case errors.Is(err, domainplugin.ErrABIMismatch):
		Error(w, http.StatusUnprocessableEntity, "E_PLUGIN_ABI", err.Error())

	default:
		slog.Error("unhandled request error", "error", err)
		Error(w, http.StatusInternalServerError, "E_INTERNAL", "internal server error")
	}
}
