package main

import (
	"path/filepath"
	"testing"

	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/config"
)

func TestOpenDatabaseSQLite(t *testing.T) {
	path := filepath.Join(t.TempDir(), "main.db")
	db, err := openDatabase(config.Config{
		DBDriver: config.DriverSQLite,
		DBDSN:    "file:" + path + "?_pragma=busy_timeout(5000)",
	})
	if err != nil {
		t.Fatal(err)
	}
	defer db.Close()
	if err := db.Ping(); err != nil {
		t.Fatal(err)
	}
}

func TestOpenDatabaseUnsupported(t *testing.T) {
	if _, err := openDatabase(config.Config{DBDriver: "postgres"}); err == nil {
		t.Fatal("expected unsupported driver error")
	}
}
