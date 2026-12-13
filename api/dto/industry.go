package dto

import "github.com/cgcodeboy/cfd-forge/internal/domain/industry"

// IndustryPackageResponse is the API shape of one L6 package.
type BenchmarkResponse struct {
	Name      string  `json:"name"`
	KPI       string  `json:"kpi"`
	Reference float64 `json:"reference"`
	Tolerance float64 `json:"tolerance"`
}

type IndustryPackageResponse struct {
	ID                string              `json:"id"`
	Name              string              `json:"name"`
	Description       string              `json:"description"`
	RecommendedModels []string            `json:"recommended_models"`
	BoundaryPreset    string              `json:"boundary_preset"`
	KPIs              []string            `json:"kpis"`
	Benchmarks        []BenchmarkResponse `json:"benchmarks,omitempty"`
}

func NewIndustryPackageResponse(pkg industry.Package) IndustryPackageResponse {
	return IndustryPackageResponse{
		ID:                pkg.ID,
		Name:              pkg.Name,
		Description:       pkg.Description,
		RecommendedModels: pkg.RecommendedModels,
		BoundaryPreset:    pkg.BoundaryPreset,
		KPIs:              pkg.KPIs,
		Benchmarks:        benchmarkResponses(pkg.Benchmarks),
	}
}

func benchmarkResponses(items []industry.Benchmark) []BenchmarkResponse {
	out := make([]BenchmarkResponse, 0, len(items))
	for _, item := range items {
		out = append(out, BenchmarkResponse{
			Name: item.Name, KPI: item.KPI, Reference: item.Reference, Tolerance: item.Tolerance,
		})
	}
	return out
}

func NewIndustryPackageResponses(items []industry.Package) []IndustryPackageResponse {
	out := make([]IndustryPackageResponse, 0, len(items))
	for _, item := range items {
		out = append(out, NewIndustryPackageResponse(item))
	}
	return out
}
