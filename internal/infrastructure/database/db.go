// Package database contains portable SQL repositories for SQLite and MySQL.
// Each repository file owns its own SQL and row DTO; there is no shared SQL
// dumping ground.
package database

import (
	"context"
	"database/sql"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
)

// DBTX is satisfied by *sql.DB and *sql.Tx.
type DBTX interface {
	ExecContext(ctx context.Context, query string, args ...any) (sql.Result, error)
	QueryContext(ctx context.Context, query string, args ...any) (*sql.Rows, error)
	QueryRowContext(ctx context.Context, query string, args ...any) *sql.Row
}

// NewRepositories binds all repository ports to one database handle.
func NewRepositories(db DBTX) port.Repositories {
	return port.Repositories{
		Simulations:  &SimulationRepository{db: db},
		CaseVersions: &CaseVersionRepository{db: db},
		Jobs:         &JobRepository{db: db},
		Sweeps:       &ParameterSweepRepository{db: db},
		Plugins:      &PluginRepository{db: db},
	}
}
