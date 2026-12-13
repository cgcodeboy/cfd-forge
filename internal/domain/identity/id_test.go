package identity

import (
	"strings"
	"testing"
)

func TestNewPrefixAndUniqueness(t *testing.T) {
	first := New("sim")
	second := New("sim")
	if !strings.HasPrefix(first, "sim_") {
		t.Fatalf("unexpected id: %s", first)
	}
	if first == second {
		t.Fatalf("ids should be unique: %s", first)
	}
	if len(strings.TrimPrefix(first, "sim_")) != 32 {
		t.Fatalf("unexpected payload length: %s", first)
	}
}
