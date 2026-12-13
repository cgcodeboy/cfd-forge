package handlers

import (
	"net/http"

	"github.com/cgcodeboy/cfd-forge/api/response"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
)

type benchmarkCheckRequest struct {
	KPIs map[string]float64 `json:"kpis"`
}

type benchmarkCheckResult struct {
	Name      string  `json:"name"`
	KPI       string  `json:"kpi"`
	Reference float64 `json:"reference"`
	Actual    float64 `json:"actual"`
	Tolerance float64 `json:"tolerance"`
	Passed    bool    `json:"passed"`
}

// CheckBenchmarks compares reported KPIs with the package's reference targets.
func (h *IndustryHandler) CheckBenchmarks(w http.ResponseWriter, r *http.Request) {
	pkg, err := h.registry.Get(r.PathValue("id"))
	if err != nil {
		response.Error(w, http.StatusNotFound, "E_NOT_FOUND", "industry package not found")
		return
	}
	var body benchmarkCheckRequest
	if !decodeJSON(w, r, &body) {
		return
	}
	results := make([]benchmarkCheckResult, 0, len(pkg.Benchmarks))
	for _, benchmark := range pkg.Benchmarks {
		actual, ok := body.KPIs[benchmark.KPI]
		passed := ok && abs(actual-benchmark.Reference) <= benchmark.Tolerance
		results = append(results, benchmarkCheckResult{
			Name: benchmark.Name, KPI: benchmark.KPI, Reference: benchmark.Reference,
			Actual: actual, Tolerance: benchmark.Tolerance, Passed: passed,
		})
	}
	response.JSON(w, http.StatusOK, map[string]any{"package_id": pkg.ID, "results": results})
}

func abs(value float64) float64 {
	if value < 0 {
		return -value
	}
	return value
}

var _ = industry.Package{}
