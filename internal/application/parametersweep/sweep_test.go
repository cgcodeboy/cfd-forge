package parametersweep

import (
	"context"
	"errors"
	"testing"
	"time"

	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	domainsweep "github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
	"github.com/cgcodeboy/cfd-forge/internal/testutil"
)

func TestSweepLifecycle(t *testing.T) {
	repos, uow := testutil.OpenDB(t)
	simulations := simapp.New(repos, uow)
	simulation, err := simulations.Create(context.Background(), "t-aero", simapp.CreateInput{
		Name: "wing", Pack: "外流气动", Mesh: "mesh", Cores: 8, Backend: "CPU",
	})
	if err != nil {
		t.Fatal(err)
	}
	service := New(repos, uow)
	ctx := context.Background()
	sweep, err := service.Create(ctx, "t-aero", CreateInput{
		SimulationID: simulation.ID, Name: "aoa", Parameter: "aoa", Values: []string{"0", "2"},
	})
	if err != nil {
		t.Fatal(err)
	}
	if sweep.Status != domainsweep.StatusIdle || len(sweep.Values) != 2 {
		t.Fatalf("unexpected sweep: %+v", sweep)
	}
	view, err := service.Run(ctx, "t-aero", sweep.ID)
	if err != nil {
		t.Fatal(err)
	}
	if view.Status != domainsweep.StatusRunning || len(view.Sweep.JobIDs) != 2 {
		t.Fatalf("unexpected run view: %+v", view)
	}
	jobs, err := repos.Jobs.List(ctx, "t-aero", domainjob.Filter{SimulationID: simulation.ID})
	if err != nil || len(jobs) != 2 {
		t.Fatalf("jobs = %d %v", len(jobs), err)
	}
	if jobs[0].Mode != "simple" || jobs[0].Tolerance != 1e-6 {
		t.Fatalf("job did not inherit case controls: %+v", jobs[0])
	}
	if _, err := service.Run(ctx, "t-aero", sweep.ID); !errors.Is(err, domainsweep.ErrAlreadyActive) {
		t.Fatalf("expected already active, got %v", err)
	}
	list, err := service.List(ctx, "t-aero")
	if err != nil || len(list) != 1 {
		t.Fatalf("list = %d %v", len(list), err)
	}
	got, err := service.Get(ctx, "t-aero", sweep.ID)
	if err != nil || got.Status != domainsweep.StatusRunning {
		t.Fatalf("get = %+v %v", got, err)
	}

	// Cancel both jobs: the derived sweep status becomes failed.
	for _, job := range jobs {
		expected := job.Status
		if job.Status == domainjob.StatusQueued {
			if err := job.MarkStaging(time.Now().UTC()); err != nil {
				t.Fatal(err)
			}
			if err := repos.Jobs.Update(ctx, job, expected); err != nil {
				t.Fatal(err)
			}
			expected = job.Status
			if err := job.MarkRunning(time.Now().UTC()); err != nil {
				t.Fatal(err)
			}
			if err := repos.Jobs.Update(ctx, job, expected); err != nil {
				t.Fatal(err)
			}
			expected = job.Status
		}
		if err := job.Cancel(time.Now().UTC()); err != nil {
			t.Fatal(err)
		}
		if err := repos.Jobs.Update(ctx, job, expected); err != nil {
			t.Fatal(err)
		}
	}
	got, err = service.Get(ctx, "t-aero", sweep.ID)
	if err != nil || got.Status != domainsweep.StatusFailed {
		t.Fatalf("expected failed sweep, got %+v %v", got, err)
	}
}
