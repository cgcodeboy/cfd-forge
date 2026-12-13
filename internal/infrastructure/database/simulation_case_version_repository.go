package database

import (
	"context"
	"database/sql"
	"encoding/json"
	"errors"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
)

const caseVersionColumns = `id, tenant_id, simulation_id, version, case_json, created_at`

type caseVersionRow struct {
	ID           string
	TenantID     string
	SimulationID string
	Version      int
	CaseJSON     string
	CreatedAt    int64
}

func (r caseVersionRow) toDomain() (*simulation.CaseVersion, error) {
	var persisted caseRow
	if r.CaseJSON != "" {
		if err := json.Unmarshal([]byte(r.CaseJSON), &persisted); err != nil {
			return nil, fmt.Errorf("decode case version: %w", err)
		}
	}
	boundaries := make(map[string]simulation.BoundarySpec, len(persisted.Boundaries))
	for name, boundary := range persisted.Boundaries {
		boundaries[name] = simulation.BoundarySpec{
			Type: boundary.Type, Value: boundary.Value, Coefficient: boundary.Coefficient,
		}
	}
	return &simulation.CaseVersion{
		ID: r.ID, TenantID: r.TenantID, SimulationID: r.SimulationID,
		Version: r.Version,
		Case: simulation.Case{
			Mesh: persisted.Mesh, Material: persisted.Material, Boundaries: boundaries,
			Solver: simulation.SolverSpec{
				MaxIterations: persisted.Solver.MaxIterations,
				Tolerance:     persisted.Solver.Tolerance,
				Scheme:        persisted.Solver.Scheme,
				Mode:          persisted.Solver.Mode,
			},
		},
		CreatedAt: fromMillis(r.CreatedAt),
	}, nil
}

// CaseVersionRepository persists case snapshots.
type CaseVersionRepository struct {
	db DBTX
}

func (r *CaseVersionRepository) Create(ctx context.Context, version *simulation.CaseVersion) error {
	encoded, err := json.Marshal(caseRowFromCase(version.Case))
	if err != nil {
		return fmt.Errorf("encode case version: %w", err)
	}
	_, err = r.db.ExecContext(ctx,
		`INSERT INTO simulation_case_versions (`+caseVersionColumns+`) VALUES (?, ?, ?, ?, ?, ?)`,
		version.ID, version.TenantID, version.SimulationID, version.Version, string(encoded), millis(version.CreatedAt),
	)
	if err != nil {
		return fmt.Errorf("insert case version: %w", err)
	}
	return nil
}

func (r *CaseVersionRepository) List(ctx context.Context, tenantID, simulationID string) ([]*simulation.CaseVersion, error) {
	rows, err := r.db.QueryContext(ctx,
		`SELECT `+caseVersionColumns+` FROM simulation_case_versions WHERE tenant_id = ? AND simulation_id = ? ORDER BY version ASC`,
		tenantID, simulationID,
	)
	if err != nil {
		return nil, fmt.Errorf("list case versions: %w", err)
	}
	defer rows.Close()
	var result []*simulation.CaseVersion
	for rows.Next() {
		var row caseVersionRow
		if err := rows.Scan(&row.ID, &row.TenantID, &row.SimulationID, &row.Version, &row.CaseJSON, &row.CreatedAt); err != nil {
			return nil, fmt.Errorf("scan case version: %w", err)
		}
		version, err := row.toDomain()
		if err != nil {
			return nil, err
		}
		result = append(result, version)
	}
	if err := rows.Err(); err != nil && !errors.Is(err, sql.ErrNoRows) {
		return nil, err
	}
	return result, nil
}
