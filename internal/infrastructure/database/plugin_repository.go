package database

import (
	"context"
	"database/sql"
	"errors"
	"fmt"

	"github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
)

const pluginColumns = `id, name, version, layer, abi, enabled, signed, description, created_at`

type pluginRow struct {
	ID          string
	Name        string
	Version     string
	Layer       string
	ABI         string
	Enabled     int
	Signed      int
	Description string
	CreatedAt   int64
}

func (r pluginRow) toDomain() *plugin.Plugin {
	return &plugin.Plugin{
		ID:          r.ID,
		Name:        r.Name,
		Version:     r.Version,
		Layer:       r.Layer,
		ABI:         r.ABI,
		Enabled:     r.Enabled != 0,
		Signed:      r.Signed != 0,
		Description: r.Description,
		CreatedAt:   fromMillis(r.CreatedAt),
	}
}

func pluginRowFrom(p *plugin.Plugin) pluginRow {
	enabled, signed := 0, 0
	if p.Enabled {
		enabled = 1
	}
	if p.Signed {
		signed = 1
	}
	return pluginRow{
		ID:          p.ID,
		Name:        p.Name,
		Version:     p.Version,
		Layer:       p.Layer,
		ABI:         p.ABI,
		Enabled:     enabled,
		Signed:      signed,
		Description: p.Description,
		CreatedAt:   millis(p.CreatedAt),
	}
}

func scanPlugin(scanner rowScanner) (*plugin.Plugin, error) {
	var row pluginRow
	err := scanner.Scan(
		&row.ID,
		&row.Name,
		&row.Version,
		&row.Layer,
		&row.ABI,
		&row.Enabled,
		&row.Signed,
		&row.Description,
		&row.CreatedAt,
	)
	if errors.Is(err, sql.ErrNoRows) {
		return nil, plugin.ErrNotFound
	}
	if err != nil {
		return nil, fmt.Errorf("scan plugin: %w", err)
	}
	return row.toDomain(), nil
}

// PluginRepository persists installed plugin metadata.
type PluginRepository struct {
	db DBTX
}

// Create inserts plugin metadata.
func (r *PluginRepository) Create(ctx context.Context, p *plugin.Plugin) error {
	row := pluginRowFrom(p)
	_, err := r.db.ExecContext(ctx,
		`INSERT INTO plugins (`+pluginColumns+`) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)`,
		row.ID, row.Name, row.Version, row.Layer, row.ABI, row.Enabled, row.Signed, row.Description, row.CreatedAt,
	)
	if err != nil {
		return fmt.Errorf("insert plugin: %w", err)
	}
	return nil
}

// GetByID returns one plugin.
func (r *PluginRepository) GetByID(ctx context.Context, id string) (*plugin.Plugin, error) {
	row := r.db.QueryRowContext(ctx,
		`SELECT `+pluginColumns+` FROM plugins WHERE id = ?`,
		id,
	)
	return scanPlugin(row)
}

// List returns all plugins ordered by layer and name.
func (r *PluginRepository) List(ctx context.Context) ([]*plugin.Plugin, error) {
	rows, err := r.db.QueryContext(ctx,
		`SELECT `+pluginColumns+` FROM plugins ORDER BY layer, name`,
	)
	if err != nil {
		return nil, fmt.Errorf("list plugins: %w", err)
	}
	defer rows.Close()

	result := make([]*plugin.Plugin, 0)
	for rows.Next() {
		p, err := scanPlugin(rows)
		if err != nil {
			return nil, err
		}
		result = append(result, p)
	}
	if err := rows.Err(); err != nil {
		return nil, fmt.Errorf("iterate plugins: %w", err)
	}
	return result, nil
}

// SetEnabled toggles a plugin.
func (r *PluginRepository) SetEnabled(ctx context.Context, id string, enabled bool) error {
	value := 0
	if enabled {
		value = 1
	}
	result, err := r.db.ExecContext(ctx, `UPDATE plugins SET enabled = ? WHERE id = ?`, value, id)
	if err != nil {
		return fmt.Errorf("set plugin enabled: %w", err)
	}
	affected, err := result.RowsAffected()
	if err != nil {
		return fmt.Errorf("set plugin enabled result: %w", err)
	}
	if affected == 0 {
		return plugin.ErrNotFound
	}
	return nil
}

// Delete removes plugin metadata.
func (r *PluginRepository) Delete(ctx context.Context, id string) error {
	result, err := r.db.ExecContext(ctx, `DELETE FROM plugins WHERE id = ?`, id)
	if err != nil {
		return fmt.Errorf("delete plugin: %w", err)
	}
	affected, err := result.RowsAffected()
	if err != nil {
		return fmt.Errorf("delete plugin result: %w", err)
	}
	if affected == 0 {
		return plugin.ErrNotFound
	}
	return nil
}
