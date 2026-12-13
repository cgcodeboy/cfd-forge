package plugin

import (
	"errors"
	"testing"
)

func TestNewValidation(t *testing.T) {
	if _, err := New("", "n", "1", "L4", HostABI, true, ""); !errors.Is(err, ErrIDRequired) {
		t.Fatalf("expected ID error, got %v", err)
	}
	if _, err := New("id", "", "1", "L4", HostABI, true, ""); !errors.Is(err, ErrNameRequired) {
		t.Fatalf("expected name error, got %v", err)
	}
	if _, err := New("id", "n", "1", "L4", "9.9", true, ""); !errors.Is(err, ErrABIMismatch) {
		t.Fatalf("expected ABI error, got %v", err)
	}
}

func TestNewAndSetEnabled(t *testing.T) {
	p, err := New("id", "name", "1.0", "L4", HostABI, true, "description")
	if err != nil {
		t.Fatal(err)
	}
	if !p.Enabled || !p.Signed || p.CreatedAt.IsZero() {
		t.Fatalf("unexpected plugin: %+v", p)
	}
	p.SetEnabled(false)
	if p.Enabled {
		t.Fatal("plugin should be disabled")
	}
}
