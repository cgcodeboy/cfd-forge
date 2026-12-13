package engine

import (
	"context"
	"io"
	"log/slog"
	"os"
	"path/filepath"
	"testing"
	"time"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	"github.com/cgcodeboy/cfd-forge/internal/testutil"
)

func testLogger() *slog.Logger {
	return slog.New(slog.NewTextHandler(io.Discard, nil))
}

func TestSimulatedRunnerTransitions(t *testing.T) {
	repos, _ := testutil.OpenDB(t)
	job, err := domainjob.New("t-aero", "sim", "wing", 6, 1e-6, "diffusion")
	if err != nil {
		t.Fatal(err)
	}
	job.CreatedAt = time.Now().UTC().Add(-2 * tickInterval)
	job.UpdatedAt = job.CreatedAt
	if err := repos.Jobs.Create(context.Background(), job); err != nil {
		t.Fatal(err)
	}
	runner := NewSimulatedRunner(repos.Jobs, testLogger())
	runner.tick(context.Background())
	got, err := repos.Jobs.GetByID(context.Background(), "t-aero", job.ID)
	if err != nil {
		t.Fatal(err)
	}
	if got.Status != domainjob.StatusStaging {
		t.Fatalf("status after tick = %s", got.Status)
	}
	// Make the staging transition old enough for the next tick.
	got.UpdatedAt = time.Now().UTC().Add(-2 * tickInterval)
	if err := repos.Jobs.Update(context.Background(), got, domainjob.StatusStaging); err != nil {
		t.Fatal(err)
	}
	runner.tick(context.Background())
	got, _ = repos.Jobs.GetByID(context.Background(), "t-aero", job.ID)
	if got.Status != domainjob.StatusRunning {
		t.Fatalf("status after second tick = %s", got.Status)
	}
}

func TestProcessRunnerStreamsEngineOutput(t *testing.T) {
	repos, _ := testutil.OpenDB(t)
	dir := t.TempDir()
	script := filepath.Join(dir, "fake-engine.sh")
	if err := os.WriteFile(script, []byte(`#!/bin/sh
echo "iter 1 residual 1.0"
sleep 0.05
echo "iter 2 residual 0.5"
echo "done iterations 2 residual 0.5"
exit 0
`), 0o755); err != nil {
		t.Fatal(err)
	}
	job, err := domainjob.New("t-aero", "sim", "wing", 2, 1e-6, "diffusion")
	if err != nil {
		t.Fatal(err)
	}
	if err := repos.Jobs.Create(context.Background(), job); err != nil {
		t.Fatal(err)
	}
	runner := NewProcessRunner(repos.Jobs, ProcessConfig{
		Binary: script, WorkDir: filepath.Join(dir, "jobs"), Tolerance: 1e-6, NX: 4, NY: 4,
	}, testLogger())
	ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer cancel()
	runner.tick(ctx)
	deadline := time.Now().Add(5 * time.Second)
	for time.Now().Before(deadline) {
		got, err := repos.Jobs.GetByID(ctx, "t-aero", job.ID)
		if err != nil {
			t.Fatal(err)
		}
		if got.Status.IsTerminal() {
			if got.Status != domainjob.StatusSucceeded {
				t.Fatalf("terminal status = %s message=%s", got.Status, got.Message)
			}
			if got.Iterations != 2 || got.Residual != 0.5 {
				t.Fatalf("unexpected final progress: %+v", got)
			}
			return
		}
		time.Sleep(50 * time.Millisecond)
	}
	t.Fatal("job did not finish")
}

func TestProcessRunnerFailsMissingBinary(t *testing.T) {
	repos, _ := testutil.OpenDB(t)
	job, err := domainjob.New("t-aero", "sim", "wing", 2, 1e-6, "diffusion")
	if err != nil {
		t.Fatal(err)
	}
	if err := repos.Jobs.Create(context.Background(), job); err != nil {
		t.Fatal(err)
	}
	runner := NewProcessRunner(repos.Jobs, ProcessConfig{
		Binary: filepath.Join(t.TempDir(), "missing-engine"), WorkDir: t.TempDir(), NX: 4, NY: 4,
	}, testLogger())
	ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer cancel()
	runner.tick(ctx)
	deadline := time.Now().Add(3 * time.Second)
	for time.Now().Before(deadline) {
		got, err := repos.Jobs.GetByID(ctx, "t-aero", job.ID)
		if err != nil {
			t.Fatal(err)
		}
		if got.Status == domainjob.StatusFailed {
			return
		}
		time.Sleep(30 * time.Millisecond)
	}
	t.Fatal("missing engine binary did not fail the job")
}

func TestSimulatedRunnerCompletesJob(t *testing.T) {
	repos, _ := testutil.OpenDB(t)
	job, err := domainjob.New("t-aero", "sim", "wing", 6, 1e-6, "diffusion")
	if err != nil {
		t.Fatal(err)
	}
	if err := job.MarkStaging(time.Now().UTC()); err != nil {
		t.Fatal(err)
	}
	if err := job.MarkRunning(time.Now().UTC()); err != nil {
		t.Fatal(err)
	}
	job.Iterations = 5
	job.UpdatedAt = time.Now().UTC().Add(-2 * tickInterval)
	if err := repos.Jobs.Create(context.Background(), job); err != nil {
		t.Fatal(err)
	}
	runner := NewSimulatedRunner(repos.Jobs, testLogger())
	runner.tick(context.Background())
	got, err := repos.Jobs.GetByID(context.Background(), "t-aero", job.ID)
	if err != nil {
		t.Fatal(err)
	}
	if got.Status != domainjob.StatusSucceeded || got.Progress != 100 {
		t.Fatalf("unexpected completed job: %+v", got)
	}
}

func TestSimulatedRunnerStopsOnContext(t *testing.T) {
	repos, _ := testutil.OpenDB(t)
	runner := NewSimulatedRunner(repos.Jobs, testLogger())
	runner.interval = time.Millisecond
	ctx, cancel := context.WithCancel(context.Background())
	done := make(chan struct{})
	go func() {
		runner.Run(ctx)
		close(done)
	}()
	cancel()
	select {
	case <-done:
	case <-time.After(time.Second):
		t.Fatal("runner did not stop")
	}
}

func TestSimulatedRunnerHonorsDependency(t *testing.T) {
	repos, _ := testutil.OpenDB(t)
	parent, _ := domainjob.New("t-aero", "sim", "wing", 6, 1e-6, "diffusion")
	parent.CreatedAt = time.Now().UTC().Add(-2 * tickInterval)
	parent.UpdatedAt = parent.CreatedAt
	if err := repos.Jobs.Create(context.Background(), parent); err != nil {
		t.Fatal(err)
	}
	child, _ := domainjob.New("t-aero", "sim", "wing", 6, 1e-6, "energy")
	child.DependsOn = parent.ID
	child.CreatedAt = time.Now().UTC().Add(-2 * tickInterval)
	child.UpdatedAt = child.CreatedAt
	if err := repos.Jobs.Create(context.Background(), child); err != nil {
		t.Fatal(err)
	}
	runner := NewSimulatedRunner(repos.Jobs, testLogger())
	runner.tick(context.Background())
	got, _ := repos.Jobs.GetByID(context.Background(), "t-aero", child.ID)
	if got.Status != domainjob.StatusQueued {
		t.Fatalf("dependent job launched before parent: %s", got.Status)
	}
	// Finish the parent and tick again; the child may now advance.
	stored, err := repos.Jobs.GetByID(context.Background(), "t-aero", parent.ID)
	if err != nil {
		t.Fatal(err)
	}
	if stored.Status == domainjob.StatusQueued {
		expected := stored.Status
		if err := stored.MarkStaging(time.Now().UTC()); err != nil {
			t.Fatal(err)
		}
		if err := repos.Jobs.Update(context.Background(), stored, expected); err != nil {
			t.Fatal(err)
		}
	}
	expected := stored.Status
	if err := stored.MarkRunning(time.Now().UTC()); err != nil {
		t.Fatal(err)
	}
	if err := repos.Jobs.Update(context.Background(), stored, expected); err != nil {
		t.Fatal(err)
	}
	expected = stored.Status
	stored.Iterations = stored.MaxIterations
	if err := stored.Finish(time.Now().UTC()); err != nil {
		t.Fatal(err)
	}
	if err := repos.Jobs.Update(context.Background(), stored, expected); err != nil {
		t.Fatal(err)
	}
	runner.tick(context.Background())
	got, _ = repos.Jobs.GetByID(context.Background(), "t-aero", child.ID)
	if got.Status == domainjob.StatusQueued {
		t.Fatalf("dependent job did not advance after parent terminal")
	}
}
