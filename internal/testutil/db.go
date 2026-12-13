// Package testutil provides shared SQLite fixtures for application tests.
package testutil

import (
	"context"
	"path/filepath"
	"testing"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database/sqlite"
)

// OpenDB creates a migrated temporary SQLite database and repositories.
func OpenDB(t testing.TB) (port.Repositories, port.UnitOfWork) {
	t.Helper()
	path := filepath.Join(t.TempDir(), "test.db")
	db, err := sqlite.Open("file:" + path + "?_pragma=busy_timeout(5000)&_pragma=journal_mode(WAL)")
	if err != nil {
		t.Fatalf("open sqlite: %v", err)
	}
	t.Cleanup(func() { _ = db.Close() })
	if err := database.Migrate(context.Background(), db, "sqlite"); err != nil {
		t.Fatalf("migrate: %v", err)
	}
	return database.NewRepositories(db), database.NewUnitOfWork(db)
}
