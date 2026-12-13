package database

import (
	"context"
	"database/sql"
	"encoding/json"
	"errors"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/domain/job"
)

const jobColumns = `id, tenant_id, simulation_id, simulation_name, status, progress, iterations, max_iterations, tolerance, engine_mode, residual, message, logs, restart_of, depends_on, created_at, updated_at, started_at, finished_at`

type jobRow struct {
	ID             string
	TenantID       string
	SimulationID   string
	SimulationName string
	Status         string
	Progress       int
	Iterations     int
	MaxIterations  int
	Tolerance      float64
	Mode           string
	Residual       float64
	Message        string
	LogsJSON       string
	RestartOf      string
	DependsOn      string
	CreatedAt      int64
	UpdatedAt      int64
	StartedAt      int64
	FinishedAt     int64
}

func (r jobRow) toDomain() (*job.Job, error) {
	logs := make([]string, 0)
	if r.LogsJSON != "" {
		if err := json.Unmarshal([]byte(r.LogsJSON), &logs); err != nil {
			return nil, fmt.Errorf("decode job logs: %w", err)
		}
	}
	return &job.Job{
		ID:             r.ID,
		TenantID:       r.TenantID,
		SimulationID:   r.SimulationID,
		SimulationName: r.SimulationName,
		Status:         job.Status(r.Status),
		Progress:       r.Progress,
		Iterations:     r.Iterations,
		MaxIterations:  r.MaxIterations,
		Tolerance:      r.Tolerance,
		Mode:           r.Mode,
		Residual:       r.Residual,
		Message:        r.Message,
		Logs:           logs,
		RestartOf:      r.RestartOf,
		DependsOn:      r.DependsOn,
		CreatedAt:      fromMillis(r.CreatedAt),
		UpdatedAt:      fromMillis(r.UpdatedAt),
		StartedAt:      fromMillis(r.StartedAt),
		FinishedAt:     fromMillis(r.FinishedAt),
	}, nil
}

func jobRowFrom(j *job.Job) (jobRow, error) {
	logs := j.Logs
	if logs == nil {
		logs = []string{}
	}
	encoded, err := json.Marshal(logs)
	if err != nil {
		return jobRow{}, fmt.Errorf("encode job logs: %w", err)
	}
	return jobRow{
		ID:             j.ID,
		TenantID:       j.TenantID,
		SimulationID:   j.SimulationID,
		SimulationName: j.SimulationName,
		Status:         string(j.Status),
		Progress:       j.Progress,
		Iterations:     j.Iterations,
		MaxIterations:  j.MaxIterations,
		Tolerance:      j.Tolerance,
		Mode:           j.Mode,
		Residual:       j.Residual,
		Message:        j.Message,
		LogsJSON:       string(encoded),
		RestartOf:      j.RestartOf,
		DependsOn:      j.DependsOn,
		CreatedAt:      millis(j.CreatedAt),
		UpdatedAt:      millis(j.UpdatedAt),
		StartedAt:      millis(j.StartedAt),
		FinishedAt:     millis(j.FinishedAt),
	}, nil
}

func scanJob(scanner rowScanner) (*job.Job, error) {
	var row jobRow
	err := scanner.Scan(
		&row.ID,
		&row.TenantID,
		&row.SimulationID,
		&row.SimulationName,
		&row.Status,
		&row.Progress,
		&row.Iterations,
		&row.MaxIterations,
		&row.Tolerance,
		&row.Mode,
		&row.Residual,
		&row.Message,
		&row.LogsJSON,
		&row.RestartOf,
		&row.DependsOn,
		&row.CreatedAt,
		&row.UpdatedAt,
		&row.StartedAt,
		&row.FinishedAt,
	)
	if errors.Is(err, sql.ErrNoRows) {
		return nil, job.ErrNotFound
	}
	if err != nil {
		return nil, fmt.Errorf("scan job: %w", err)
	}
	return row.toDomain()
}

// JobRepository persists jobs.
type JobRepository struct {
	db DBTX
}

// Create inserts a job.
func (r *JobRepository) Create(ctx context.Context, j *job.Job) error {
	row, err := jobRowFrom(j)
	if err != nil {
		return err
	}
	_, err = r.db.ExecContext(ctx,
		`INSERT INTO jobs (`+jobColumns+`) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`,
		row.ID, row.TenantID, row.SimulationID, row.SimulationName, row.Status, row.Progress, row.Iterations, row.MaxIterations, row.Tolerance, row.Mode,
		row.Residual, row.Message, row.LogsJSON, row.RestartOf, row.DependsOn, row.CreatedAt, row.UpdatedAt, row.StartedAt, row.FinishedAt,
	)
	if err != nil {
		return fmt.Errorf("insert job: %w", err)
	}
	return nil
}

// GetByID returns a tenant-scoped job.
func (r *JobRepository) GetByID(ctx context.Context, tenantID, id string) (*job.Job, error) {
	row := r.db.QueryRowContext(ctx,
		`SELECT `+jobColumns+` FROM jobs WHERE tenant_id = ? AND id = ?`,
		tenantID, id,
	)
	return scanJob(row)
}

// List returns tenant-scoped jobs newest first.
func (r *JobRepository) List(ctx context.Context, tenantID string, filter job.Filter) ([]*job.Job, error) {
	query := `SELECT ` + jobColumns + ` FROM jobs WHERE tenant_id = ?`
	args := []any{tenantID}
	if filter.SimulationID != "" {
		query += ` AND simulation_id = ?`
		args = append(args, filter.SimulationID)
	}
	if filter.Status != "" {
		query += ` AND status = ?`
		args = append(args, string(filter.Status))
	}
	limit := filter.Limit
	if limit <= 0 || limit > 500 {
		limit = 100
	}
	query += ` ORDER BY created_at DESC LIMIT ?`
	args = append(args, limit)

	rows, err := r.db.QueryContext(ctx, query, args...)
	if err != nil {
		return nil, fmt.Errorf("list jobs: %w", err)
	}
	defer rows.Close()

	result := make([]*job.Job, 0)
	for rows.Next() {
		j, err := scanJob(rows)
		if err != nil {
			return nil, err
		}
		result = append(result, j)
	}
	if err := rows.Err(); err != nil {
		return nil, fmt.Errorf("iterate jobs: %w", err)
	}
	return result, nil
}

// ListActive returns queued/staging/running jobs for the job runner.
func (r *JobRepository) ListActive(ctx context.Context) ([]*job.Job, error) {
	rows, err := r.db.QueryContext(ctx,
		`SELECT `+jobColumns+` FROM jobs WHERE status IN (?, ?, ?) ORDER BY created_at ASC`,
		string(job.StatusQueued), string(job.StatusStaging), string(job.StatusRunning),
	)
	if err != nil {
		return nil, fmt.Errorf("list active jobs: %w", err)
	}
	defer rows.Close()

	result := make([]*job.Job, 0)
	for rows.Next() {
		j, err := scanJob(rows)
		if err != nil {
			return nil, err
		}
		result = append(result, j)
	}
	if err := rows.Err(); err != nil {
		return nil, fmt.Errorf("iterate active jobs: %w", err)
	}
	return result, nil
}

// Update writes a job only if it is still in expectedStatus. This prevents a
// runner tick from overwriting a concurrent pause or cancel.
func (r *JobRepository) Update(ctx context.Context, j *job.Job, expectedStatus job.Status) error {
	row, err := jobRowFrom(j)
	if err != nil {
		return err
	}
	result, err := r.db.ExecContext(ctx,
		`UPDATE jobs SET status = ?, progress = ?, iterations = ?, max_iterations = ?, tolerance = ?, engine_mode = ?, residual = ?, message = ?, logs = ?, restart_of = ?, depends_on = ?, updated_at = ?, started_at = ?, finished_at = ? WHERE id = ? AND tenant_id = ? AND status = ?`,
		row.Status, row.Progress, row.Iterations, row.MaxIterations, row.Tolerance, row.Mode, row.Residual, row.Message, row.LogsJSON, row.RestartOf, row.DependsOn,
		row.UpdatedAt, row.StartedAt, row.FinishedAt, row.ID, row.TenantID, string(expectedStatus),
	)
	if err != nil {
		return fmt.Errorf("update job: %w", err)
	}
	affected, err := result.RowsAffected()
	if err != nil {
		return fmt.Errorf("update job result: %w", err)
	}
	if affected == 0 {
		return job.ErrConflict
	}
	return nil
}

// CountActiveBySimulation returns jobs that block simulation deletion.
func (r *JobRepository) CountActiveBySimulation(ctx context.Context, simulationID string) (int, error) {
	var count int
	err := r.db.QueryRowContext(ctx,
		`SELECT COUNT(*) FROM jobs WHERE simulation_id = ? AND status IN (?, ?, ?, ?, ?)`,
		simulationID,
		string(job.StatusQueued),
		string(job.StatusStaging),
		string(job.StatusRunning),
		string(job.StatusPaused),
		string(job.StatusFinalizing),
	).Scan(&count)
	if err != nil {
		return 0, fmt.Errorf("count active jobs: %w", err)
	}
	return count, nil
}
