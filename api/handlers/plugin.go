package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/response"
	pluginapp "github.com/cgcodeboy/cfd-forge/internal/application/plugin"
)

// PluginHandler serves plugin registry endpoints.
type PluginHandler struct {
	service *pluginapp.Service
}

// NewPluginHandler constructs a plugin handler.
func NewPluginHandler(service *pluginapp.Service) *PluginHandler {
	return &PluginHandler{service: service}
}

// List returns installed plugins.
func (h *PluginHandler) List(w http.ResponseWriter, r *http.Request) {
	items, err := h.service.List(r.Context())
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewPluginResponses(items))
}

// Install registers plugin metadata.
func (h *PluginHandler) Install(w http.ResponseWriter, r *http.Request) {
	var body dto.InstallPluginRequest
	if !decodeJSON(w, r, &body) {
		return
	}
	item, err := h.service.Install(r.Context(), pluginapp.InstallInput{
		ID:          body.ID,
		Name:        body.Name,
		Version:     body.Version,
		Layer:       body.Layer,
		ABI:         body.ABI,
		Signed:      body.Signed,
		Description: body.Description,
	})
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusCreated, dto.NewPluginResponse(item))
}

// Enable enables a plugin.
func (h *PluginHandler) Enable(w http.ResponseWriter, r *http.Request) {
	item, err := h.service.Enable(r.Context(), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewPluginResponse(item))
}

// Disable disables a plugin.
func (h *PluginHandler) Disable(w http.ResponseWriter, r *http.Request) {
	item, err := h.service.Disable(r.Context(), r.PathValue("id"))
	if err != nil {
		response.FromError(w, err)
		return
	}
	response.JSON(w, http.StatusOK, dto.NewPluginResponse(item))
}

// Uninstall removes a plugin registration.
func (h *PluginHandler) Uninstall(w http.ResponseWriter, r *http.Request) {
	if err := h.service.Uninstall(r.Context(), r.PathValue("id")); err != nil {
		response.FromError(w, err)
		return
	}
	w.WriteHeader(http.StatusNoContent)
}
