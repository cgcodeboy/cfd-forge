// Package parametersweep defines a batch of design points built from one
// simulation definition. Each design point becomes a Job.
package parametersweep

import (
	"context"
	"errors"
	"strings"
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/identity"
)

// Status describes the execution state of a parameter sweep.
type Status string

const (
	StatusIdle    Status = "IDLE"
	StatusRunning Status = "RUNNING"
	StatusDone    Status = "DONE"
	StatusFailed  Status = "FAILED"
)

var (
	ErrNotFound      = errors.New("parameter sweep not found")
	ErrNameRequired  = errors.New("parameter sweep name is required")
	ErrNoValues      = errors.New("parameter sweep requires at least one value")
	ErrAlreadyActive = errors.New("parameter sweep is already running")
	ErrAlreadyDone   = errors.New("parameter sweep is already complete")
)

// ParameterSweep groups design points of one simulation.
type ParameterSweep struct {
	ID           string
	TenantID     string
	SimulationID string
	Name         string
	Parameter    string
	Values       []string
	JobIDs       []string
	Status       Status
	CreatedAt    time.Time
}

// New creates an idle parameter sweep.
func New(tenantID, simulationID, name, parameter string, values []string) (*ParameterSweep, error) {
	clean := make([]string, 0, len(values))
	for _, v := range values {
		if v = strings.TrimSpace(v); v != "" {
			clean = append(clean, v)
		}
	}
	s := &ParameterSweep{
		ID:           identity.New("sweep"),
		TenantID:     tenantID,
		SimulationID: simulationID,
		Name:         strings.TrimSpace(name),
		Parameter:    strings.TrimSpace(parameter),
		Values:       clean,
		Status:       StatusIdle,
		CreatedAt:    time.Now().UTC(),
	}
	switch {
	case s.Name == "":
		return nil, ErrNameRequired
	case s.Parameter == "":
		return nil, ErrNameRequired
	case len(s.Values) == 0:
		return nil, ErrNoValues
	}
	return s, nil
}

// Start marks the sweep as running and records its job IDs.
func (s *ParameterSweep) Start(jobIDs []string) error {
	switch s.Status {
	case StatusRunning:
		return ErrAlreadyActive
	case StatusDone:
		return ErrAlreadyDone
	}
	s.Status = StatusRunning
	s.JobIDs = append([]string(nil), jobIDs...)
	return nil
}

// SetStatus records a terminal status computed from its jobs.
func (s *ParameterSweep) SetStatus(status Status) {
	s.Status = status
}

// Repository is the persistence port for ParameterSweep.
type Repository interface {
	Create(ctx context.Context, s *ParameterSweep) error
	GetByID(ctx context.Context, tenantID, id string) (*ParameterSweep, error)
	List(ctx context.Context, tenantID string) ([]*ParameterSweep, error)
	Update(ctx context.Context, s *ParameterSweep) error
}
