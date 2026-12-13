package job

import (
	"context"
	"errors"
	"testing"
	"time"

	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/testutil"
)

func setup(t *testing.T) (*Service, string) {
	t.Helper()
	repos, uow := testutil.OpenDB(t)
	simulations := simapp.New(repos, uow)
	simulation, err := simulations.Create(context.Background(), "t-aero", simapp.CreateInput{
		Name: "wing", Pack: "外流气动", Mesh: "mesh", Cores: 8, Backend: "CPU",
	})
	if err != nil {
		t.Fatal(err)
	}
	return New(repos, uow), simulation.ID
}

func TestSubmitInheritsCaseAndLifecycle(t *testing.T) {
	service, simulationID := setup(t)
	ctx := context.Background()
	created, err := service.Submit(ctx, "t-aero", simulationID, SubmitInput{})
	if err != nil {
		t.Fatal(err)
	}
	if created.MaxIterations != 300 || created.Tolerance != 1e-6 || created.Mode != "simple" {
		t.Fatalf("case controls not inherited: %+v", created)
	}
	if created.Status != domainjob.StatusQueued {
		t.Fatalf("status = %s", created.Status)
	}
	paused, err := service.Pause(ctx, "t-aero", created.ID)
	if err == nil || paused != nil {
		t.Fatalf("pause queued job should fail: %+v %v", paused, err)
	}
	if _, err := service.Cancel(ctx, "t-aero", created.ID); err != nil {
		t.Fatal(err)
	}
	restarted, err := service.Restart(ctx, "t-aero", created.ID)
	if err != nil {
		t.Fatal(err)
	}
	if restarted.Mode != created.Mode || restarted.MaxIterations != created.MaxIterations {
		t.Fatalf("restart did not inherit controls: %+v", restarted)
	}
	if _, err := service.Get(ctx, "t-aero", restarted.ID); err != nil {
		t.Fatal(err)
	}
	list, err := service.List(ctx, "t-aero", domainjob.Filter{})
	if err != nil || len(list) != 2 {
		t.Fatalf("list = %d %v", len(list), err)
	}
}

func TestSubmitErrors(t *testing.T) {
	service, simulationID := setup(t)
	ctx := context.Background()
	if _, err := service.Submit(ctx, "t-other", simulationID, SubmitInput{}); !errors.Is(err, domainsimulation.ErrNotFound) {
		t.Fatalf("expected not found, got %v", err)
	}
	created, err := service.Submit(ctx, "t-aero", simulationID, SubmitInput{MaxIterations: 5, Tolerance: 1e-3})
	if err != nil {
		t.Fatal(err)
	}
	if created.MaxIterations != 5 || created.Tolerance != 1e-3 || created.Mode != "simple" {
		t.Fatalf("input controls not honored: %+v", created)
	}
	if _, err := service.Pause(ctx, "t-aero", created.ID); err == nil {
		t.Fatal("pause queued job should fail")
	}
	if _, err := service.Resume(ctx, "t-aero", created.ID); err == nil {
		t.Fatal("resume queued job should fail")
	}
	if _, err := service.Cancel(ctx, "t-aero", created.ID); err != nil {
		t.Fatal(err)
	}
}

func TestWatchCancelsBelowThreshold(t *testing.T) {
	service, simulationID := setup(t)
	ctx := context.Background()
	created, err := service.Submit(ctx, "t-aero", simulationID, SubmitInput{})
	if err != nil {
		t.Fatal(err)
	}
	watched, err := service.Watch(ctx, "t-aero", created.ID, 2.0, 10*time.Millisecond, time.Second)
	if err != nil {
		t.Fatal(err)
	}
	if watched.Status != domainjob.StatusCancelled {
		t.Fatalf("watched status = %s", watched.Status)
	}
}

func TestSubmitSequenceCreatesDependencyChain(t *testing.T) {
	service, simulationID := setup(t)
	jobs, err := service.SubmitSequence(context.Background(), "t-aero", simulationID, []SequenceStep{
		{Mode: "projection"}, {Mode: "energy"}, {Mode: "reacting"},
	})
	if err != nil {
		t.Fatal(err)
	}
	if len(jobs) != 3 {
		t.Fatalf("sequence length = %d", len(jobs))
	}
	if jobs[0].DependsOn != "" || jobs[1].DependsOn != jobs[0].ID || jobs[2].DependsOn != jobs[1].ID {
		t.Fatalf("dependency chain = %q %q %q", jobs[0].DependsOn, jobs[1].DependsOn, jobs[2].DependsOn)
	}
}
