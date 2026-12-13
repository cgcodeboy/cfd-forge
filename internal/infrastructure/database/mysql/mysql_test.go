package mysql

import "testing"

func TestOpenInvalidDSN(t *testing.T) {
	if _, err := Open(""); err == nil {
		t.Fatal("empty DSN should fail")
	}
	if _, err := Open("not-a-valid-dsn"); err == nil {
		t.Fatal("invalid DSN should fail")
	}
}
