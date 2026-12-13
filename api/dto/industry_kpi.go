package dto

// KPIEvaluationRequest is the body accepted by the package KPI endpoint.
type KPIEvaluationRequest struct {
	Drag            float64   `json:"drag"`
	Lift            float64   `json:"lift"`
	Moment          float64   `json:"moment"`
	DynamicPressure float64   `json:"dynamic_pressure"`
	ReferenceArea   float64   `json:"reference_area"`
	Chord           float64   `json:"chord"`
	ShaftPower      float64   `json:"shaft_power"`
	HydraulicPower  float64   `json:"hydraulic_power"`
	InletPressure   float64   `json:"inlet_pressure"`
	OutletPressure  float64   `json:"outlet_pressure"`
	MassFlow        float64   `json:"mass_flow"`
	Field           []float64 `json:"field"`
	Temperature     []float64 `json:"temperature"`
	Emissions       []float64 `json:"emissions"`
}

// KPIEvaluationResponse is the package-specific KPI result.
type KPIEvaluationResponse struct {
	PackageID string             `json:"package_id"`
	KPIs      map[string]float64 `json:"kpis"`
}
