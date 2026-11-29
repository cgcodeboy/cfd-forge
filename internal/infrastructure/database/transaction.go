package database

import (
	"context"
	"database/sql"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
)

// UnitOfWork runs application operations in a SQL transaction.
type UnitOfWork struct {
	db *sql.DB
}

// NewUnitOfWork constructs a transaction manager.
func NewUnitOfWork(db *sql.DB) *UnitOfWork {
	return &UnitOfWork{db: db}
}

// WithinTransaction supplies transaction-bound repositories.
func (u *UnitOfWork) WithinTransaction(ctx context.Context, fn func(context.Context, port.Repositories) error) error {
	tx, err := u.db.BeginTx(ctx, nil)
	if err != nil {
		return fmt.Errorf("begin transaction: %w", err)
	}
	if err := fn(ctx, NewRepositories(tx)); err != nil {
		_ = tx.Rollback()
		return err
	}
	if err := tx.Commit(); err != nil {
		return fmt.Errorf("commit transaction: %w", err)
	}
	return nil
}
