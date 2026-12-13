package simulation

import (
	"errors"
	"testing"
)

func TestNewValidation(t *testing.T) {
	cases := []struct {
		name, pack, backend string
		cores               int
		want                error
	}{
		{"", "p", "CPU", 1, ErrNameRequired},
		{"n", "", "CPU", 1, ErrPackRequired},
		{"n", "p", "CPU", 0, ErrInvalidCores},
		{"n", "p", "TPU", 1, ErrInvalidBackend},
	}
	for _, tc := range cases {
		if _, err := New("t", tc.name, tc.pack, "mesh", tc.cores, tc.backend); !errors.Is(err, tc.want) {
			t.Fatalf("case %+v got %v want %v", tc, err, tc.want)
		}
	}
}

func TestNewDefaultsAndLifecycle(t *testing.T) {
	s, err := New("t", " wing ", " 外流气动 ", " mesh ", 8, " cpu ")
	if err != nil {
		t.Fatal(err)
	}
	if s.Name != "wing" || s.Pack != "外流气动" || s.Backend != "CPU" {
		t.Fatalf("unexpected simulation: %+v", s)
	}
	if s.Status != StatusDraft || s.Version != 1 {
		t.Fatalf("unexpected status/version: %+v", s)
	}
	if s.Case.Mesh != "mesh" || s.Case.Solver.Mode != "diffusion" || s.Case.Material != "default" {
		t.Fatalf("unexpected default case: %+v", s.Case)
	}
	if err := s.CanDelete(1); !errors.Is(err, ErrActiveJobs) {
		t.Fatalf("expected active jobs error, got %v", err)
	}
	if err := s.CanDelete(0); err != nil {
		t.Fatal(err)
	}
	s.MarkReady()
	if s.Status != StatusReady {
		t.Fatal("expected ready")
	}
	s.MarkError()
	if s.Status != StatusError {
		t.Fatal("expected error status")
	}
}

func TestUpdateCaseDefaultsAndVersion(t *testing.T) {
	s, _ := New("t", "n", "p", "mesh", 1, "CPU")
	version := s.Version
	s.UpdateCase(Case{})
	if s.Version != version+1 {
		t.Fatalf("version = %d", s.Version)
	}
	if s.Case.Mesh != "mesh" || s.Case.Material != "default" || s.Case.Solver.Mode != "diffusion" {
		t.Fatalf("defaults not applied: %+v", s.Case)
	}
	s.UpdateCase(Case{Material: "air", Solver: SolverSpec{Mode: "simple", MaxIterations: 10, Tolerance: 1e-4}})
	if s.Case.Material != "air" || s.Case.Solver.Mode != "simple" || s.Case.Solver.Scheme != "upwind" {
		t.Fatalf("case not updated: %+v", s.Case)
	}
}
