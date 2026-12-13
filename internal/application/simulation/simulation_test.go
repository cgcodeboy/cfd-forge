package simulation

import (
	"context"
	"errors"
	"testing"

	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/testutil"
)

func TestSimulationLifecycle(t *testing.T) {
	repos, uow := testutil.OpenDB(t)
	service := New(repos, uow)
	ctx := context.Background()
	created, err := service.Create(ctx, "t-aero", CreateInput{
		Name: "wing", Pack: "外流气动", Mesh: "mesh", Cores: 8, Backend: "CPU",
	})
	if err != nil {
		t.Fatal(err)
	}
	if created.Status != simulation.StatusReady || created.Case.Solver.Mode != "simple" || created.Case.Material != "air" {
		t.Fatalf("unexpected created simulation: %+v", created)
	}
	got, err := service.Get(ctx, "t-aero", created.ID)
	if err != nil || got.ID != created.ID {
		t.Fatalf("get = %+v %v", got, err)
	}
	list, err := service.List(ctx, "t-aero")
	if err != nil || len(list) != 1 {
		t.Fatalf("list = %d %v", len(list), err)
	}
	updated, err := service.UpdateCase(ctx, "t-aero", created.ID, simulation.Case{
		Material: "water", Solver: simulation.SolverSpec{Mode: "projection", MaxIterations: 12, Tolerance: 1e-4},
	})
	if err != nil {
		t.Fatal(err)
	}
	if updated.Case.Material != "water" || updated.Case.Solver.Mode != "projection" || updated.Version != created.Version+1 {
		t.Fatalf("unexpected updated: %+v", updated)
	}
	if err := service.Delete(ctx, "t-aero", created.ID); err != nil {
		t.Fatal(err)
	}
	if _, err := service.Get(ctx, "t-aero", created.ID); !errors.Is(err, simulation.ErrNotFound) {
		t.Fatalf("expected not found, got %v", err)
	}
}

func TestCreateValidationAndOverride(t *testing.T) {
	repos, uow := testutil.OpenDB(t)
	service := New(repos, uow)
	ctx := context.Background()
	if _, err := service.Create(ctx, "t-aero", CreateInput{Name: "", Pack: "p", Cores: 1, Backend: "CPU"}); !errors.Is(err, simulation.ErrNameRequired) {
		t.Fatalf("expected validation error, got %v", err)
	}
	created, err := service.Create(ctx, "t-aero", CreateInput{
		Name: "n", Pack: "自定义包", Mesh: "m", Cores: 1, Backend: "CPU",
		Case: &simulation.Case{Material: "custom", Solver: simulation.SolverSpec{Mode: "diffusion"}},
	})
	if err != nil {
		t.Fatal(err)
	}
	if created.Case.Mesh != "m" || created.Case.Material != "custom" {
		t.Fatalf("case override not applied: %+v", created.Case)
	}
}
