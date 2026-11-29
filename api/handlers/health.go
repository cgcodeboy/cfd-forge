package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/response"
	"github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

// Health serves liveness information.
func Health(w http.ResponseWriter, r *http.Request) {
	response.JSON(w, http.StatusOK, map[string]string{
		"status":  "ok",
		"service": "cfd-forge",
		"abi":     plugin.HostABI,
	})
}
