package industry

import (
	"strings"
	"testing"
)

func TestRegistryAndPresets(t *testing.T) {
	registry := DefaultRegistry()
	if len(registry.List()) != 5 {
		t.Fatalf("packages = %d", len(registry.List()))
	}
	if _, err := registry.Get("missing"); err == nil {
		t.Fatal("expected missing package error")
	}
	pkg, err := registry.Get("external_aero")
	if err != nil || pkg.Name != "外流气动" {
		t.Fatalf("unexpected package: %+v %v", pkg, err)
	}
	preset, ok := PresetForPack("外流气动")
	if !ok || preset.Material != "air" || preset.SolverMode != "simple" || preset.Boundaries["west"].Type != "inlet" {
		t.Fatalf("unexpected preset: %+v", preset)
	}
	if _, ok := PresetForPack("unknown"); ok {
		t.Fatal("unknown pack should not have preset")
	}
}

func TestKPIsAndReport(t *testing.T) {
	aero := Aero(2, 4, 1, 1, 1, 0.5)
	if aero.CD != 2 || aero.CL != 4 || aero.CM != 2 {
		t.Fatalf("unexpected aero: %+v", aero)
	}
	turbo := Turbomachinery(100, 80, 1, 2, 3)
	if turbo.Efficiency != 0.8 || turbo.PressureRatio != 2 || turbo.MassFlow != 3 {
		t.Fatalf("unexpected turbo: %+v", turbo)
	}
	if MixingUniformity([]float64{1, 1, 1}) != 0 {
		t.Fatal("uniform field should have zero coefficient")
	}
	if MixingUniformity([]float64{0, 1}) <= 0 {
		t.Fatal("non-uniform field should have positive coefficient")
	}
	combustion := Combustion([]float64{1000, 1200}, []float64{0.1, 0.2})
	if combustion.OutletTemperature != 1200 || combustion.EmissionsIndex < 0.29 || combustion.EmissionsIndex > 0.31 {
		t.Fatalf("unexpected combustion: %+v", combustion)
	}
	report := BuildReportTemplate(pkgByName(t, "external_aero"))
	if !strings.Contains(report.Markdown, "行业报告模板") || !strings.Contains(report.Markdown, "cd") {
		t.Fatalf("unexpected report: %s", report.Markdown)
	}
}

func pkgByName(t *testing.T, id string) Package {
	t.Helper()
	pkg, err := DefaultRegistry().Get(id)
	if err != nil {
		t.Fatal(err)
	}
	return pkg
}
