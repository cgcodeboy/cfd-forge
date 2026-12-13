package job

import (
	"errors"
	"testing"
	"time"
)

func TestJobLifecycle(t *testing.T) {
	start := time.Date(2026, 1, 1, 10, 0, 0, 0, time.UTC)
	j, err := New("t-aero", "sim_1", "wing", 12, 1e-6, "diffusion")
	if err != nil {
		t.Fatalf("New: %v", err)
	}
	if j.Status != StatusQueued {
		t.Fatalf("status = %s, want QUEUED", j.Status)
	}
	if err := j.MarkStaging(start); err != nil {
		t.Fatalf("MarkStaging: %v", err)
	}
	if err := j.MarkRunning(start.Add(time.Second)); err != nil {
		t.Fatalf("MarkRunning: %v", err)
	}
	if err := j.Advance(start.Add(2*time.Second), 6); err != nil {
		t.Fatalf("Advance: %v", err)
	}
	if j.Iterations != 6 || j.Progress != 50 {
		t.Fatalf("iterations/progress = %d/%d, want 6/50", j.Iterations, j.Progress)
	}
	if err := j.Pause(start.Add(3 * time.Second)); err != nil {
		t.Fatalf("Pause: %v", err)
	}
	if err := j.Advance(start.Add(4*time.Second), 6); !errors.Is(err, ErrInvalidTransition) {
		t.Fatalf("Advance while paused error = %v, want ErrInvalidTransition", err)
	}
	if err := j.Resume(start.Add(5 * time.Second)); err != nil {
		t.Fatalf("Resume: %v", err)
	}
	if err := j.Advance(start.Add(6*time.Second), 6); err != nil {
		t.Fatalf("Advance: %v", err)
	}
	if err := j.Finish(start.Add(7 * time.Second)); err != nil {
		t.Fatalf("Finish: %v", err)
	}
	if j.Status != StatusSucceeded || j.Progress != 100 {
		t.Fatalf("final status/progress = %s/%d", j.Status, j.Progress)
	}
	if j.Residual > 1e-5 {
		t.Fatalf("residual = %v, want <= 1e-5", j.Residual)
	}
}

func TestJobCancelAndTerminalTransitions(t *testing.T) {
	j, err := New("t-aero", "sim_1", "wing", 60, 1e-6, "diffusion")
	if err != nil {
		t.Fatalf("New: %v", err)
	}
	now := time.Now().UTC()
	if err := j.Cancel(now); err != nil {
		t.Fatalf("Cancel queued job: %v", err)
	}
	if j.Status != StatusCancelled {
		t.Fatalf("status = %s, want CANCELLED", j.Status)
	}
	if err := j.Cancel(now); !errors.Is(err, ErrInvalidTransition) {
		t.Fatalf("second Cancel error = %v, want ErrInvalidTransition", err)
	}
	if err := j.Pause(now); !errors.Is(err, ErrInvalidTransition) {
		t.Fatalf("Pause terminal error = %v, want ErrInvalidTransition", err)
	}
}

func TestJobDefaultsAndValidation(t *testing.T) {
	j, err := New("t-aero", "sim_1", "wing", 0, 1e-6, "diffusion")
	if err != nil {
		t.Fatalf("New: %v", err)
	}
	if j.MaxIterations != 60 {
		t.Fatalf("MaxIterations = %d, want 60", j.MaxIterations)
	}
	if _, err := New("t-aero", "sim_1", "wing", 10001, 1e-6, "diffusion"); !errors.Is(err, ErrInvalidIterations) {
		t.Fatalf("New error = %v, want ErrInvalidIterations", err)
	}
}
