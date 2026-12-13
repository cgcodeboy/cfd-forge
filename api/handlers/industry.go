package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/dto"
	"github.com/cgcodeboy/cfd-forge/api/response"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
)

// IndustryHandler serves L6 package metadata and KPI evaluation.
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

// ReportTemplate returns the package-specific Markdown report skeleton.
func (h *IndustryHandler) ReportTemplate(w http.ResponseWriter, r *http.Request) {
	pkg, err := h.registry.Get(r.PathValue("id"))
	if err != nil {
		response.Error(w, http.StatusNotFound, "E_NOT_FOUND", "industry package not found")
		return
	}
	template := industry.BuildReportTemplate(pkg)
	response.JSON(w, http.StatusOK, dto.ReportTemplateResponse{
		Title:    template.Title,
		Markdown: template.Markdown,
	})
}

// Evaluate computes package KPIs from a generic request body.
func (h *IndustryHandler) Evaluate(w http.ResponseWriter, r *http.Request) {
	id := r.PathValue("id")
	if _, err := h.registry.Get(id); err != nil {
		response.Error(w, http.StatusNotFound, "E_NOT_FOUND", "industry package not found")
		return
	}
	var body dto.KPIEvaluationRequest
	if !decodeJSON(w, r, &body) {
		return
	}
	kpis := map[string]float64{}
	switch id {
	case "external_aero":
		aero := industry.Aero(body.Drag, body.Lift, body.Moment, body.DynamicPressure, body.ReferenceArea, body.Chord)
		kpis["cd"] = aero.CD
		kpis["cl"] = aero.CL
		kpis["cm"] = aero.CM
	case "turbomachinery":
		turbo := industry.Turbomachinery(body.ShaftPower, body.HydraulicPower, body.InletPressure, body.OutletPressure, body.MassFlow)
		kpis["efficiency"] = turbo.Efficiency
		kpis["pressure_ratio"] = turbo.PressureRatio
		kpis["mass_flow"] = turbo.MassFlow
	case "mixing":
		kpis["uniformity"] = industry.MixingUniformity(body.Field)
	case "combustion":
		combustion := industry.Combustion(body.Temperature, body.Emissions)
		kpis["outlet_temperature"] = combustion.OutletTemperature
		kpis["emissions_index"] = combustion.EmissionsIndex
	default:
		response.Error(w, http.StatusBadRequest, "E_KPI_UNSUPPORTED", "package has no KPI evaluator")
		return
	}
	response.JSON(w, http.StatusOK, dto.KPIEvaluationResponse{PackageID: id, KPIs: kpis})
}
