package database

import (
	"context"
	"database/sql"
	"encoding/json"
	"errors"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
)

const parameterSweepColumns = `id, tenant_id, simulation_id, name, parameter, values_json, job_ids_json, status, created_at`

type parameterSweepRow struct {
	ID           string
	TenantID     string
	SimulationID string
	Name         string
	Parameter    string
	ValuesJSON   string
	JobIDsJSON   string
	Status       string
	CreatedAt    int64
}

func (r parameterSweepRow) toDomain() (*parametersweep.ParameterSweep, error) {
	var values []string
	if r.ValuesJSON != "" {
		if err := json.Unmarshal([]byte(r.ValuesJSON), &values); err != nil {
			return nil, fmt.Errorf("decode sweep values: %w", err)
		}
	}
	var jobIDs []string
	if r.JobIDsJSON != "" {
		if err := json.Unmarshal([]byte(r.JobIDsJSON), &jobIDs); err != nil {
			return nil, fmt.Errorf("decode sweep jobs: %w", err)
		}
	}
	return &parametersweep.ParameterSweep{
		ID:           r.ID,
		TenantID:     r.TenantID,
		SimulationID: r.SimulationID,
		Name:         r.Name,
		Parameter:    r.Parameter,
		Values:       values,
		JobIDs:       jobIDs,
		Status:       parametersweep.Status(r.Status),
		CreatedAt:    fromMillis(r.CreatedAt),
	}, nil
}

func parameterSweepRowFrom(s *parametersweep.ParameterSweep) (parameterSweepRow, error) {
	values, err := json.Marshal(s.Values)
	if err != nil {
		return parameterSweepRow{}, fmt.Errorf("encode sweep values: %w", err)
	}
	jobIDs, err := json.Marshal(s.JobIDs)
	if err != nil {
		return parameterSweepRow{}, fmt.Errorf("encode sweep jobs: %w", err)
	}
	return parameterSweepRow{
		ID:           s.ID,
		TenantID:     s.TenantID,
		SimulationID: s.SimulationID,
		Name:         s.Name,
		Parameter:    s.Parameter,
		ValuesJSON:   string(values),
		JobIDsJSON:   string(jobIDs),
		Status:       string(s.Status),
		CreatedAt:    millis(s.CreatedAt),
	}, nil
}

func scanParameterSweep(scanner rowScanner) (*parametersweep.ParameterSweep, error) {
	var row parameterSweepRow
	err := scanner.Scan(
		&row.ID,
		&row.TenantID,
		&row.SimulationID,
		&row.Name,
		&row.Parameter,
		&row.ValuesJSON,
		&row.JobIDsJSON,
		&row.Status,
		&row.CreatedAt,
	)
	if errors.Is(err, sql.ErrNoRows) {
		return nil, parametersweep.ErrNotFound
	}
	if err != nil {
		return nil, fmt.Errorf("scan parameter sweep: %w", err)
	}
	return row.toDomain()
}

// ParameterSweepRepository persists parameter sweeps.
type ParameterSweepRepository struct {
	db DBTX
}

// Create inserts a sweep.
func (r *ParameterSweepRepository) Create(ctx context.Context, s *parametersweep.ParameterSweep) error {
	row, err := parameterSweepRowFrom(s)
	if err != nil {
		return err
	}
	_, err = r.db.ExecContext(ctx,
		`INSERT INTO parameter_sweeps (`+parameterSweepColumns+`) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)`,
		row.ID, row.TenantID, row.SimulationID, row.Name, row.Parameter, row.ValuesJSON, row.JobIDsJSON, row.Status, row.CreatedAt,
	)
	if err != nil {
		return fmt.Errorf("insert parameter sweep: %w", err)
	}
	return nil
}

// GetByID returns a tenant-scoped sweep.
func (r *ParameterSweepRepository) GetByID(ctx context.Context, tenantID, id string) (*parametersweep.ParameterSweep, error) {
	row := r.db.QueryRowContext(ctx,
		`SELECT `+parameterSweepColumns+` FROM parameter_sweeps WHERE tenant_id = ? AND id = ?`,
		tenantID, id,
	)
	return scanParameterSweep(row)
}

// List returns tenant-scoped sweeps newest first.
func (r *ParameterSweepRepository) List(ctx context.Context, tenantID string) ([]*parametersweep.ParameterSweep, error) {
	rows, err := r.db.QueryContext(ctx,
		`SELECT `+parameterSweepColumns+` FROM parameter_sweeps WHERE tenant_id = ? ORDER BY created_at DESC`,
		tenantID,
	)
	if err != nil {
		return nil, fmt.Errorf("list parameter sweeps: %w", err)
	}
	defer rows.Close()

	result := make([]*parametersweep.ParameterSweep, 0)
	for rows.Next() {
		s, err := scanParameterSweep(rows)
		if err != nil {
			return nil, err
		}
		result = append(result, s)
	}
	if err := rows.Err(); err != nil {
		return nil, fmt.Errorf("iterate parameter sweeps: %w", err)
	}
	return result, nil
}

// Update changes the mutable sweep fields.
func (r *ParameterSweepRepository) Update(ctx context.Context, s *parametersweep.ParameterSweep) error {
	row, err := parameterSweepRowFrom(s)
	if err != nil {
		return err
	}
	result, err := r.db.ExecContext(ctx,
		`UPDATE parameter_sweeps SET values_json = ?, job_ids_json = ?, status = ? WHERE tenant_id = ? AND id = ?`,
		row.ValuesJSON, row.JobIDsJSON, row.Status, row.TenantID, row.ID,
	)
	if err != nil {
		return fmt.Errorf("update parameter sweep: %w", err)
	}
	affected, err := result.RowsAffected()
	if err != nil {
		return fmt.Errorf("update parameter sweep result: %w", err)
	}
	if affected == 0 {
		return parametersweep.ErrNotFound
	}
	return nil
}
