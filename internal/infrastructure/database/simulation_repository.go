package database

import (
	"context"
	"database/sql"
	"encoding/json"
	"errors"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

const simulationColumns = `id, tenant_id, name, pack, mesh, cores, backend, case_json, status, version, created_at, updated_at`

type boundaryRow struct {
	Type        string  `json:"type"`
	Value       float64 `json:"value"`
	Coefficient float64 `json:"coefficient,omitempty"`
}

type solverRow struct {
	MaxIterations int     `json:"max_iterations"`
	Tolerance     float64 `json:"tolerance"`
	Scheme        string  `json:"scheme"`
	Mode          string  `json:"mode"`
}

type caseRow struct {
	Mesh       string                 `json:"mesh"`
	Material   string                 `json:"material"`
	Boundaries map[string]boundaryRow `json:"boundaries"`
	Solver     solverRow              `json:"solver"`
}

type simulationRow struct {
	ID        string
	TenantID  string
	Name      string
	Pack      string
	Mesh      string
	Cores     int
	Backend   string
	CaseJSON  string
	Status    string
	Version   int
	CreatedAt int64
	UpdatedAt int64
}

func (r simulationRow) toDomain() *simulation.Simulation {
	var persisted caseRow
	if r.CaseJSON != "" {
		_ = json.Unmarshal([]byte(r.CaseJSON), &persisted)
	}
	boundaries := make(map[string]simulation.BoundarySpec, len(persisted.Boundaries))
	for name, boundary := range persisted.Boundaries {
		boundaries[name] = simulation.BoundarySpec{
			Type:        boundary.Type,
			Value:       boundary.Value,
			Coefficient: boundary.Coefficient,
		}
	}
	caseSpec := simulation.Case{
		Mesh:       persisted.Mesh,
		Material:   persisted.Material,
		Boundaries: boundaries,
		Solver: simulation.SolverSpec{
			MaxIterations: persisted.Solver.MaxIterations,
			Tolerance:     persisted.Solver.Tolerance,
			Scheme:        persisted.Solver.Scheme,
			Mode:          persisted.Solver.Mode,
		},
	}
	if caseSpec.Mesh == "" {
		caseSpec = simulation.DefaultCase(r.Mesh)
	}
	return &simulation.Simulation{
		ID:        r.ID,
		TenantID:  r.TenantID,
		Name:      r.Name,
		Pack:      r.Pack,
		Mesh:      r.Mesh,
		Cores:     r.Cores,
		Backend:   r.Backend,
		Case:      caseSpec,
		Status:    simulation.Status(r.Status),
		Version:   r.Version,
		CreatedAt: fromMillis(r.CreatedAt),
		UpdatedAt: fromMillis(r.UpdatedAt),
	}
}

func caseRowFromCase(c simulation.Case) caseRow {
	boundaries := make(map[string]boundaryRow, len(c.Boundaries))
	for name, boundary := range c.Boundaries {
		boundaries[name] = boundaryRow{
			Type: boundary.Type, Value: boundary.Value, Coefficient: boundary.Coefficient,
		}
	}
	return caseRow{
		Mesh: c.Mesh, Material: c.Material, Boundaries: boundaries,
		Solver: solverRow{
			MaxIterations: c.Solver.MaxIterations, Tolerance: c.Solver.Tolerance,
			Scheme: c.Solver.Scheme, Mode: c.Solver.Mode,
		},
	}
}

func simulationRowFrom(s *simulation.Simulation) simulationRow {
	boundaries := make(map[string]boundaryRow, len(s.Case.Boundaries))
	for name, boundary := range s.Case.Boundaries {
		boundaries[name] = boundaryRow{
			Type:        boundary.Type,
			Value:       boundary.Value,
			Coefficient: boundary.Coefficient,
		}
	}
	encoded, _ := json.Marshal(caseRow{
		Mesh:       s.Case.Mesh,
		Material:   s.Case.Material,
		Boundaries: boundaries,
		Solver: solverRow{
			MaxIterations: s.Case.Solver.MaxIterations,
			Tolerance:     s.Case.Solver.Tolerance,
			Scheme:        s.Case.Solver.Scheme,
			Mode:          s.Case.Solver.Mode,
		},
	})
	return simulationRow{
		ID:        s.ID,
		TenantID:  s.TenantID,
		Name:      s.Name,
		Pack:      s.Pack,
		Mesh:      s.Mesh,
		Cores:     s.Cores,
		Backend:   s.Backend,
		CaseJSON:  string(encoded),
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
		&row.CaseJSON,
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
		`INSERT INTO simulations (`+simulationColumns+`) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`,
		row.ID, row.TenantID, row.Name, row.Pack, row.Mesh, row.Cores, row.Backend, row.CaseJSON, row.Status, row.Version, row.CreatedAt, row.UpdatedAt,
	)
	if err != nil {
		return fmt.Errorf("insert simulation: %w", err)
	}
	return nil
}

// Update persists the mutable simulation definition and case.
func (r *SimulationRepository) Update(ctx context.Context, s *simulation.Simulation) error {
	row := simulationRowFrom(s)
	result, err := r.db.ExecContext(ctx,
		`UPDATE simulations SET name = ?, pack = ?, mesh = ?, cores = ?, backend = ?, case_json = ?, status = ?, version = ?, updated_at = ? WHERE tenant_id = ? AND id = ?`,
		row.Name, row.Pack, row.Mesh, row.Cores, row.Backend, row.CaseJSON, row.Status, row.Version, row.UpdatedAt, row.TenantID, row.ID,
	)
	if err != nil {
		return fmt.Errorf("update simulation: %w", err)
	}
	affected, err := result.RowsAffected()
	if err != nil {
		return fmt.Errorf("update simulation result: %w", err)
	}
	if affected == 0 {
		return simulation.ErrNotFound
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
