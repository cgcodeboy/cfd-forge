package dto

import "github.com/cgcodeboy/cfd-forge/internal/domain/industry"

// IndustryPackageResponse is the API shape of one L6 package.
type IndustryPackageResponse struct {
	ID                string   `json:"id"`
	Name              string   `json:"name"`
	Description       string   `json:"description"`
	RecommendedModels []string `json:"recommended_models"`
	BoundaryPreset    string   `json:"boundary_preset"`
	KPIs              []string `json:"kpis"`
}

func NewIndustryPackageResponse(pkg industry.Package) IndustryPackageResponse {
	return IndustryPackageResponse{
		ID:                pkg.ID,
		Name:              pkg.Name,
		Description:       pkg.Description,
		RecommendedModels: pkg.RecommendedModels,
		BoundaryPreset:    pkg.BoundaryPreset,
		KPIs:              pkg.KPIs,
	}
}

func NewIndustryPackageResponses(items []industry.Package) []IndustryPackageResponse {
	out := make([]IndustryPackageResponse, 0, len(items))
	for _, item := range items {
		out = append(out, NewIndustryPackageResponse(item))
	}
	return out
}
