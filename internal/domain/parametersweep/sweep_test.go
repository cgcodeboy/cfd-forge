package parametersweep

import (
	"errors"
	"testing"
)

func TestNewValidationAndDefaults(t *testing.T) {
	if _, err := New("t", "s", " ", "aoa", []string{"1"}); !errors.Is(err, ErrNameRequired) {
		t.Fatalf("expected name error, got %v", err)
	}
	if _, err := New("t", "s", "name", " ", []string{"1"}); !errors.Is(err, ErrNameRequired) {
		t.Fatalf("expected parameter error, got %v", err)
	}
	if _, err := New("t", "s", "name", "aoa", []string{"", " "}); !errors.Is(err, ErrNoValues) {
		t.Fatalf("expected values error, got %v", err)
	}
	s, err := New("t", "s", " name ", " aoa ", []string{" 1 ", "", "2"})
	if err != nil {
		t.Fatal(err)
	}
	if s.Status != StatusIdle || len(s.Values) != 2 || s.Values[0] != "1" {
		t.Fatalf("unexpected sweep: %+v", s)
	}
}

func TestStartAndStatus(t *testing.T) {
	s, _ := New("t", "s", "name", "aoa", []string{"1"})
	if err := s.Start([]string{"j1", "j2"}); err != nil {
		t.Fatal(err)
	}
	if s.Status != StatusRunning || len(s.JobIDs) != 2 {
		t.Fatalf("unexpected start state: %+v", s)
	}
	if err := s.Start([]string{"j3"}); !errors.Is(err, ErrAlreadyActive) {
		t.Fatalf("expected already active, got %v", err)
	}
	s.SetStatus(StatusDone)
	if err := s.Start([]string{"j4"}); !errors.Is(err, ErrAlreadyDone) {
		t.Fatalf("expected already done, got %v", err)
	}
}
