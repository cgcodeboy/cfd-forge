// Package industry defines the template metadata for the L6 solution packs.
package industry

import (
	"errors"
	"sort"
)

var ErrNotFound = errors.New("industry package not found")

// Benchmark is a reference KPI target for a package.
type Benchmark struct {
	Name      string
	KPI       string
	Reference float64
	Tolerance float64
}

// Package is the metadata needed to turn the generic solver into an industry
// workflow. It intentionally does not own solver code.
type Package struct {
	ID                string
	Name              string
	Description       string
	RecommendedModels []string
	BoundaryPreset    string
	KPIs              []string
	Benchmarks        []Benchmark
}

// Registry stores industry package definitions.
type Registry struct {
	packages map[string]Package
}

func NewRegistry(packages ...Package) *Registry {
	registry := &Registry{packages: make(map[string]Package, len(packages))}
	for _, pkg := range packages {
		registry.packages[pkg.ID] = pkg
	}
	return registry
}

func (r *Registry) Get(id string) (Package, error) {
	pkg, ok := r.packages[id]
	if !ok {
		return Package{}, ErrNotFound
	}
	return pkg, nil
}

func (r *Registry) List() []Package {
	out := make([]Package, 0, len(r.packages))
	for _, pkg := range r.packages {
		out = append(out, pkg)
	}
	sort.Slice(out, func(i, j int) bool { return out[i].ID < out[j].ID })
	return out
}

// DefaultRegistry returns the five L6 packages from the architecture SVG.
func DefaultRegistry() *Registry {
	return NewRegistry(
		Package{
			ID: "external_aero", Name: "外流气动",
			Description:       "汽车/飞行器外流模板：风洞、地面/车轮预设、气动力指标。",
			RecommendedModels: []string{"rans_sst", "transition_gamma_retheta", "les_smagorinsky"},
			BoundaryPreset:    "wind_tunnel",
			KPIs:              []string{"cd", "cl", "cm"},
			Benchmarks: []Benchmark{
				{Name: "Ahmed body Cd", KPI: "cd", Reference: 0.285, Tolerance: 0.03},
			},
		},
		Package{
			ID: "turbomachinery", Name: "叶轮机械",
			Description:       "风机/泵/涡轮模板：旋转域、功率效率、尾迹与载荷。",
			RecommendedModels: []string{"mrf", "rans_sst"},
			BoundaryPreset:    "rotating_zone",
			KPIs:              []string{"efficiency", "pressure_ratio", "mass_flow"},
		},
		Package{
			ID: "mixing", Name: "混合过程",
			Description:       "搅拌/反应器模板：动桨叶、混合时间、均匀度与传质。",
			RecommendedModels: []string{"vof", "euler_euler", "power_law"},
			BoundaryPreset:    "stirred_tank",
			KPIs:              []string{"mixing_time", "uniformity", "mass_transfer"},
		},
		Package{
			ID: "combustion", Name: "动力燃烧",
			Description:       "发动机/燃烧室模板：可压内流、喷雾燃烧、热与排放。",
			RecommendedModels: []string{"euler_compressible", "edc", "do_radiation"},
			BoundaryPreset:    "combustor",
			KPIs:              []string{"temperature", "emissions", "pressure_loss"},
		},
		Package{
			ID: "custom", Name: "自定义包",
			Description:       "行业扩展脚手架：注册 BC 模板、Functional、算例与报告钩子。",
			RecommendedModels: []string{"custom"},
			BoundaryPreset:    "custom",
			KPIs:              []string{"custom"},
		},
	)
}

// BoundaryPreset describes one default boundary in an industry package.
type BoundaryPreset struct {
	Type  string
	Value float64
}

// CasePreset is the default Case material/solver/boundary template for a pack.
type CasePreset struct {
	Material   string
	SolverMode string
	Boundaries map[string]BoundaryPreset
}

// PresetForPack maps ecosystem pack names/ids to a case preset.
func PresetForPack(pack string) (CasePreset, bool) {
	switch pack {
	case "外流气动", "external_aero":
		return CasePreset{
			Material: "air", SolverMode: "simple",
			Boundaries: map[string]BoundaryPreset{
				"west": {Type: "inlet", Value: 1.0}, "east": {Type: "outlet"},
				"south": {Type: "wall"}, "north": {Type: "wall"},
			},
		}, true
	case "叶轮机械", "turbomachinery":
		return CasePreset{
			Material: "air", SolverMode: "simple",
			Boundaries: map[string]BoundaryPreset{"west": {Type: "inlet", Value: 1.0}, "east": {Type: "outlet"}},
		}, true
	case "混合过程", "mixing":
		return CasePreset{
			Material: "water", SolverMode: "simple",
			Boundaries: map[string]BoundaryPreset{"west": {Type: "inlet", Value: 1.0}, "east": {Type: "outlet"}},
		}, true
	case "动力燃烧", "combustion":
		return CasePreset{
			Material: "methane-air", SolverMode: "reacting",
			Boundaries: map[string]BoundaryPreset{"west": {Type: "inlet", Value: 1.0}, "east": {Type: "outlet"}},
		}, true
	case "自定义包", "custom":
		return CasePreset{Material: "default", SolverMode: "diffusion", Boundaries: map[string]BoundaryPreset{}}, true
	default:
		return CasePreset{}, false
	}
}
