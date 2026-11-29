package database

import (
	"context"
	"database/sql"
	"errors"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

const simulationColumns = `id, tenant_id, name, pack, mesh, cores, backend, status, version, created_at, updated_at`

type simulationRow struct {
	ID        string
	TenantID  string
	Name      string
	Pack      string
	Mesh      string
	Cores     int
	Backend   string
	Status    string
	Version   int
	CreatedAt int64
	UpdatedAt int64
}

func (r simulationRow) toDomain() *simulation.Simulation {
	return &simulation.Simulation{
		ID:        r.ID,
		TenantID:  r.TenantID,
		Name:      r.Name,
		Pack:      r.Pack,
		Mesh:      r.Mesh,
		Cores:     r.Cores,
		Backend:   r.Backend,
		Status:    simulation.Status(r.Status),
		Version:   r.Version,
		CreatedAt: fromMillis(r.CreatedAt),
		UpdatedAt: fromMillis(r.UpdatedAt),
	}
}

func simulationRowFrom(s *simulation.Simulation) simulationRow {
	return simulationRow{
		ID:        s.ID,
		TenantID:  s.TenantID,
		Name:      s.Name,
		Pack:      s.Pack,
		Mesh:      s.Mesh,
		Cores:     s.Cores,
		Backend:   s.Backend,
		Status:    string(s.Status),
		Version:   s.Version,
		CreatedAt: millis(s.CreatedAt),
		UpdatedAt: millis(s.UpdatedAt),
	}
}

type rowScanner interface {
	Scan(dest ...any) error
}

func scanSimulation(scanner rowScanner) (*simulation.Simulation, error) {
	var row simulationRow
	err := scanner.Scan(
		&row.ID,
		&row.TenantID,
		&row.Name,
		&row.Pack,
		&row.Mesh,
		&row.Cores,
		&row.Backend,
		&row.Status,
		&row.Version,
		&row.CreatedAt,
		&row.UpdatedAt,
	)
	if errors.Is(err, sql.ErrNoRows) {
		return nil, simulation.ErrNotFound
	}
	if err != nil {
		return nil, fmt.Errorf("scan simulation: %w", err)
	}
	return row.toDomain(), nil
}

// SimulationRepository persists simulations.
type SimulationRepository struct {
	db DBTX
}

// Create inserts a simulation.
func (r *SimulationRepository) Create(ctx context.Context, s *simulation.Simulation) error {
	row := simulationRowFrom(s)
	_, err := r.db.ExecContext(ctx,
		`INSERT INTO simulations (`+simulationColumns+`) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`,
		row.ID, row.TenantID, row.Name, row.Pack, row.Mesh, row.Cores, row.Backend, row.Status, row.Version, row.CreatedAt, row.UpdatedAt,
	)
	if err != nil {
		return fmt.Errorf("insert simulation: %w", err)
	}
	return nil
}

// GetByID returns a tenant-scoped simulation.
func (r *SimulationRepository) GetByID(ctx context.Context, tenantID, id string) (*simulation.Simulation, error) {
	row := r.db.QueryRowContext(ctx,
		`SELECT `+simulationColumns+` FROM simulations WHERE tenant_id = ? AND id = ?`,
		tenantID, id,
	)
	return scanSimulation(row)
}

// List returns tenant-scoped simulations newest first.
func (r *SimulationRepository) List(ctx context.Context, tenantID string) ([]*simulation.Simulation, error) {
	rows, err := r.db.QueryContext(ctx,
		`SELECT `+simulationColumns+` FROM simulations WHERE tenant_id = ? ORDER BY created_at DESC`,
		tenantID,
	)
	if err != nil {
		return nil, fmt.Errorf("list simulations: %w", err)
	}
	defer rows.Close()

	result := make([]*simulation.Simulation, 0)
	for rows.Next() {
		s, err := scanSimulation(rows)
		if err != nil {
			return nil, err
		}
		result = append(result, s)
	}
	if err := rows.Err(); err != nil {
		return nil, fmt.Errorf("iterate simulations: %w", err)
	}
	return result, nil
}

// Delete removes a tenant-scoped simulation.
func (r *SimulationRepository) Delete(ctx context.Context, tenantID, id string) error {
	result, err := r.db.ExecContext(ctx, `DELETE FROM simulations WHERE tenant_id = ? AND id = ?`, tenantID, id)
	if err != nil {
		return fmt.Errorf("delete simulation: %w", err)
	}
	affected, err := result.RowsAffected()
	if err != nil {
		return fmt.Errorf("delete simulation result: %w", err)
	}
	if affected == 0 {
		return simulation.ErrNotFound
	}
	return nil
}
