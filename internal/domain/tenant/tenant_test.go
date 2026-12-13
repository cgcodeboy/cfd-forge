package tenant

import "testing"

func TestNormalize(t *testing.T) {
	if Normalize("") != DefaultID {
		t.Fatalf("empty tenant should default")
	}
	if Normalize("t-ht") != "t-ht" {
		t.Fatalf("explicit tenant should be preserved")
	}
}
