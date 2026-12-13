package database_test

import (
	"context"
	"errors"
	"path/filepath"
	"testing"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/tenant"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database/sqlite"
)

func openExtraDB(t *testing.T) (port.Repositories, port.UnitOfWork) {
	t.Helper()
	ctx := context.Background()
	dsn := "file:" + filepath.Join(t.TempDir(), "extra.db") + "?_pragma=busy_timeout(5000)&_pragma=journal_mode(WAL)"
	db, err := sqlite.Open(dsn)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(func() { _ = db.Close() })
	if err := database.Migrate(ctx, db, "sqlite"); err != nil {
		t.Fatal(err)
	}
	repos := database.NewRepositories(db)
	return repos, database.NewUnitOfWork(db)
}

func TestSimulationCaseRoundTripAndTenant(t *testing.T) {
	ctx := context.Background()
	repos, _ := openExtraDB(t)
	simulations := repos.Simulations
	sim, err := simulation.New("t-aero", "wing", "外流气动", "mesh", 8, "CPU")
	if err != nil {
		t.Fatal(err)
	}
	sim.UpdateCase(simulation.Case{
		Mesh: "mesh", Material: "air",
		Boundaries: map[string]simulation.BoundarySpec{"west": {Type: "inlet", Value: 1}},
		Solver:     simulation.SolverSpec{MaxIterations: 12, Tolerance: 1e-5, Scheme: "upwind", Mode: "projection"},
	})
	if err := simulations.Create(ctx, sim); err != nil {
		t.Fatal(err)
	}
	got, err := simulations.GetByID(ctx, "t-aero", sim.ID)
	if err != nil {
		t.Fatal(err)
	}
	if got.Case.Material != "air" || got.Case.Solver.Mode != "projection" || got.Case.Boundaries["west"].Type != "inlet" {
		t.Fatalf("case roundtrip failed: %+v", got.Case)
	}
	if len(got.Case.Boundaries) != 1 {
		t.Fatalf("boundaries = %+v", got.Case.Boundaries)
	}
	if list, err := simulations.List(ctx, "t-ht"); err != nil || len(list) != 0 {
		t.Fatalf("tenant isolation failed: %d %v", len(list), err)
	}
	if err := simulations.Update(ctx, got); err != nil {
		t.Fatal(err)
	}
	if err := simulations.Delete(ctx, "t-aero", sim.ID); err != nil {
		t.Fatal(err)
	}
	if _, err := simulations.GetByID(ctx, "t-aero", sim.ID); !errors.Is(err, simulation.ErrNotFound) {
		t.Fatalf("expected not found, got %v", err)
	}
}

func TestJobFiltersAndActiveList(t *testing.T) {
	ctx := context.Background()
	repos, _ := openExtraDB(t)
	jobs := repos.Jobs
	sim, _ := simulation.New("t-aero", "wing", "p", "m", 1, "CPU")
	j, err := job.New("t-aero", sim.ID, sim.Name, 20, 1e-7, "sst")
	if err != nil {
		t.Fatal(err)
	}
	if err := jobs.Create(ctx, j); err != nil {
		t.Fatal(err)
	}
	got, err := jobs.GetByID(ctx, "t-aero", j.ID)
	if err != nil || got.Tolerance != 1e-7 || got.Mode != "sst" {
		t.Fatalf("job roundtrip = %+v %v", got, err)
	}
	active, err := jobs.ListActive(ctx)
	if err != nil || len(active) != 1 {
		t.Fatalf("active = %d %v", len(active), err)
	}
	filtered, err := jobs.List(ctx, "t-aero", job.Filter{Status: job.StatusQueued, Limit: 10})
	if err != nil || len(filtered) != 1 {
		t.Fatalf("filtered = %d %v", len(filtered), err)
	}
	if _, err := jobs.GetByID(ctx, "t-ht", j.ID); !errors.Is(err, job.ErrNotFound) {
		t.Fatalf("tenant isolation failed: %v", err)
	}
}

func TestSeedDemo(t *testing.T) {
	ctx := context.Background()
	dsn := "file:" + filepath.Join(t.TempDir(), "seed.db") + "?_pragma=busy_timeout(5000)&_pragma=journal_mode(WAL)"
	db, err := sqlite.Open(dsn)
	if err != nil {
		t.Fatal(err)
	}
	defer db.Close()
	if err := database.Migrate(ctx, db, "sqlite"); err != nil {
		t.Fatal(err)
	}
	repos := database.NewRepositories(db)
	if err := database.SeedDemo(ctx, repos); err != nil {
		t.Fatal(err)
	}
	simulations, err := repos.Simulations.List(ctx, tenant.DefaultID)
	if err != nil || len(simulations) != 3 {
		t.Fatalf("seeded simulations = %d %v", len(simulations), err)
	}
	plugins, err := repos.Plugins.List(ctx)
	if err != nil || len(plugins) != 5 {
		t.Fatalf("seeded plugins = %d %v", len(plugins), err)
	}
}

func TestTransactionRollback(t *testing.T) {
	ctx := context.Background()
	dsn := "file:" + filepath.Join(t.TempDir(), "tx.db") + "?_pragma=busy_timeout(5000)&_pragma=journal_mode(WAL)"
	db, err := sqlite.Open(dsn)
	if err != nil {
		t.Fatal(err)
	}
	defer db.Close()
	if err := database.Migrate(ctx, db, "sqlite"); err != nil {
		t.Fatal(err)
	}
	repos := database.NewRepositories(db)
	uow := database.NewUnitOfWork(db)
	sim, _ := simulation.New(tenant.DefaultID, "rollback", "p", "m", 1, "CPU")
	err = uow.WithinTransaction(ctx, func(ctx context.Context, txRepos port.Repositories) error {
		if err := txRepos.Simulations.Create(ctx, sim); err != nil {
			return err
		}
		return errors.New("stop")
	})
	if err == nil {
		t.Fatal("expected transaction error")
	}
	if list, _ := repos.Simulations.List(ctx, tenant.DefaultID); len(list) != 0 {
		t.Fatalf("transaction should not persist: %d", len(list))
	}
}
