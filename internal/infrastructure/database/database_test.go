package database_test

import (
	"context"
	"errors"
	"path/filepath"
	"testing"

	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
	"github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
	"github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/tenant"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database/sqlite"
)

func TestSQLiteRepositories(t *testing.T) {
	ctx := context.Background()
	dsn := "file:" + filepath.Join(t.TempDir(), "test.db") + "?_pragma=busy_timeout(5000)&_pragma=journal_mode(WAL)"
	db, err := sqlite.Open(dsn)
	if err != nil {
		t.Fatalf("open sqlite: %v", err)
	}
	defer db.Close()
	if err := database.Migrate(ctx, db, "sqlite"); err != nil {
		t.Fatalf("migrate: %v", err)
	}
	if err := database.Migrate(ctx, db, "sqlite"); err != nil {
		t.Fatalf("second migrate: %v", err)
	}
	repos := database.NewRepositories(db)

	sim, err := simulation.New(tenant.DefaultID, "wing", "外流气动", "2.4M hex", 512, "CPU")
	if err != nil {
		t.Fatalf("new simulation: %v", err)
	}
	sim.MarkReady()
	if err := repos.Simulations.Create(ctx, sim); err != nil {
		t.Fatalf("create simulation: %v", err)
	}
	gotSim, err := repos.Simulations.GetByID(ctx, tenant.DefaultID, sim.ID)
	if err != nil {
		t.Fatalf("get simulation: %v", err)
	}
	if gotSim.Name != sim.Name || gotSim.Status != simulation.StatusReady {
		t.Fatalf("got simulation = %+v", gotSim)
	}
	list, err := repos.Simulations.List(ctx, tenant.DefaultID)
	if err != nil || len(list) != 1 {
		t.Fatalf("list simulations = %d, %v", len(list), err)
	}

	j, err := job.New(tenant.DefaultID, sim.ID, sim.Name, 60, 1e-6, "diffusion")
	if err != nil {
		t.Fatalf("new job: %v", err)
	}
	if err := repos.Jobs.Create(ctx, j); err != nil {
		t.Fatalf("create job: %v", err)
	}
	active, err := repos.Jobs.CountActiveBySimulation(ctx, sim.ID)
	if err != nil || active != 1 {
		t.Fatalf("active jobs = %d, %v", active, err)
	}
	expected := j.Status
	if err := j.MarkStaging(j.CreatedAt); err != nil {
		t.Fatalf("mark staging: %v", err)
	}
	if err := repos.Jobs.Update(ctx, j, expected); err != nil {
		t.Fatalf("update job: %v", err)
	}
	if err := repos.Jobs.Update(ctx, j, expected); !errors.Is(err, job.ErrConflict) {
		t.Fatalf("stale update error = %v, want ErrConflict", err)
	}
	jobs, err := repos.Jobs.List(ctx, tenant.DefaultID, job.Filter{SimulationID: sim.ID})
	if err != nil || len(jobs) != 1 || jobs[0].Status != job.StatusStaging {
		t.Fatalf("list jobs = %+v, %v", jobs, err)
	}

	sweep, err := parametersweep.New(tenant.DefaultID, sim.ID, "aoa", "aoa", []string{"-2", "0", "2"})
	if err != nil {
		t.Fatalf("new sweep: %v", err)
	}
	if err := repos.Sweeps.Create(ctx, sweep); err != nil {
		t.Fatalf("create sweep: %v", err)
	}
	if err := sweep.Start([]string{j.ID}); err != nil {
		t.Fatalf("start sweep: %v", err)
	}
	if err := repos.Sweeps.Update(ctx, sweep); err != nil {
		t.Fatalf("update sweep: %v", err)
	}
	gotSweep, err := repos.Sweeps.GetByID(ctx, tenant.DefaultID, sweep.ID)
	if err != nil || gotSweep.Status != parametersweep.StatusRunning {
		t.Fatalf("get sweep = %+v, %v", gotSweep, err)
	}

	p, err := plugin.New("L4-TURB", "湍流", "1.2.0", "L4", plugin.HostABI, true, "test")
	if err != nil {
		t.Fatalf("new plugin: %v", err)
	}
	if err := repos.Plugins.Create(ctx, p); err != nil {
		t.Fatalf("create plugin: %v", err)
	}
	if err := repos.Plugins.SetEnabled(ctx, p.ID, false); err != nil {
		t.Fatalf("disable plugin: %v", err)
	}
	gotPlugin, err := repos.Plugins.GetByID(ctx, p.ID)
	if err != nil || gotPlugin.Enabled {
		t.Fatalf("plugin = %+v, %v", gotPlugin, err)
	}
	if err := repos.Plugins.Delete(ctx, p.ID); err != nil {
		t.Fatalf("delete plugin: %v", err)
	}
	if _, err := repos.Plugins.GetByID(ctx, p.ID); !errors.Is(err, plugin.ErrNotFound) {
		t.Fatalf("plugin after delete error = %v", err)
	}
}
