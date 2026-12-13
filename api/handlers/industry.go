package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/response"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
)

// IndustryHandler serves L6 package metadata.
type IndustryHandler struct {
	registry *industry.Registry
}

func NewIndustryHandler(registry *industry.Registry) *IndustryHandler {
	return &IndustryHandler{registry: registry}
}

// List returns all registered industry packages.
func (h *IndustryHandler) List(w http.ResponseWriter, r *http.Request) {
	response.JSON(w, http.StatusOK, dto.NewIndustryPackageResponses(h.registry.List()))
}
