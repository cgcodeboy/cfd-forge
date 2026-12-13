// Package simulation defines the versioned simulation definition aggregate.
// A Simulation is the reproducible input set (mesh, physics, boundaries and
// solver controls); a Job is one execution of it.
package simulation

import (
	"context"
	"errors"
	"strings"
	"time"

	"github.com/cgcodeboy/cfd-forge/internal/domain/identity"
)

// Status describes the configuration lifecycle of a simulation.
type Status string

const (
	StatusDraft Status = "DRAFT"
	StatusReady Status = "READY"
	StatusError Status = "ERROR"
)

var (
	ErrNotFound       = errors.New("simulation not found")
	ErrNameRequired   = errors.New("simulation name is required")
	ErrPackRequired   = errors.New("simulation package is required")
	ErrInvalidCores   = errors.New("simulation cores must be positive")
	ErrInvalidBackend = errors.New("simulation backend must be CPU or GPU")
	ErrActiveJobs     = errors.New("simulation has active jobs")
)

// BoundarySpec is one named boundary condition in a case.
type BoundarySpec struct {
	Type        string
	Value       float64
	Coefficient float64
}

// SolverSpec is the numerical control block of a case.
type SolverSpec struct {
	MaxIterations int
	Tolerance     float64
	Scheme        string
	Mode          string
}

// Case is the structured, reproducible input set bound to a simulation.
type Case struct {
	Mesh       string
	Material   string
	Boundaries map[string]BoundarySpec
	Solver     SolverSpec
}

// DefaultCase returns the initial case built from the simulation mesh.
func DefaultCase(mesh string) Case {
	return Case{
		Mesh:       mesh,
		Material:   "default",
		Boundaries: map[string]BoundarySpec{},
		Solver:     SolverSpec{MaxIterations: 300, Tolerance: 1e-6, Scheme: "upwind", Mode: "diffusion"},
	}
}

// CaseVersion is an immutable snapshot of a case definition.
type CaseVersion struct {
	ID           string
	TenantID     string
	SimulationID string
	Version      int
	Case         Case
	CreatedAt    time.Time
}

// Simulation is the aggregate root for one reproducible simulation case.
type Simulation struct {
	ID        string
	TenantID  string
	Name      string
	Pack      string
	Mesh      string
	Cores     int
	Backend   string
	Case      Case
	Status    Status
	Version   int
	CreatedAt time.Time
	UpdatedAt time.Time
}

// New creates a draft simulation. The caller persists it through a
// Repository.
func New(tenantID, name, pack, mesh string, cores int, backend string) (*Simulation, error) {
	now := time.Now().UTC()
	s := &Simulation{
		ID:        identity.New("sim"),
		TenantID:  tenantID,
		Name:      strings.TrimSpace(name),
		Pack:      strings.TrimSpace(pack),
		Mesh:      strings.TrimSpace(mesh),
		Cores:     cores,
		Backend:   strings.ToUpper(strings.TrimSpace(backend)),
		Case:      DefaultCase(strings.TrimSpace(mesh)),
		Status:    StatusDraft,
		Version:   1,
		CreatedAt: now,
		UpdatedAt: now,
	}
	if err := s.Validate(); err != nil {
		return nil, err
	}
	return s, nil
}

// Validate checks invariants that must hold before persistence.
func (s *Simulation) Validate() error {
	switch {
	case strings.TrimSpace(s.Name) == "":
		return ErrNameRequired
	case strings.TrimSpace(s.Pack) == "":
		return ErrPackRequired
	case s.Cores <= 0:
		return ErrInvalidCores
	case s.Backend != "CPU" && s.Backend != "GPU":
		return ErrInvalidBackend
	}
	return nil
}

// CanDelete refuses deletion while jobs are still active.
func (s *Simulation) CanDelete(activeJobs int) error {
	if activeJobs > 0 {
		return ErrActiveJobs
	}
	return nil
}

// UpdateCase replaces the structured case and bumps the definition version.
func (s *Simulation) UpdateCase(c Case) {
	if c.Mesh == "" {
		c.Mesh = s.Mesh
	}
	if c.Material == "" {
		c.Material = "default"
	}
	if c.Boundaries == nil {
		c.Boundaries = map[string]BoundarySpec{}
	}
	if c.Solver.MaxIterations <= 0 {
		c.Solver.MaxIterations = 300
	}
	if c.Solver.Tolerance <= 0 {
		c.Solver.Tolerance = 1e-6
	}
	if c.Solver.Mode == "" {
		c.Solver.Mode = "diffusion"
	}
	if c.Solver.Scheme == "" {
		c.Solver.Scheme = "upwind"
	}
	s.Case = c
	s.Version++
	s.UpdatedAt = time.Now().UTC()
}

// MarkReady moves a validated draft to the ready state.
func (s *Simulation) MarkReady() {
	s.Status = StatusReady
	s.UpdatedAt = time.Now().UTC()
}

// MarkError records that the simulation configuration cannot be submitted.
func (s *Simulation) MarkError() {
	s.Status = StatusError
	s.UpdatedAt = time.Now().UTC()
}

// CaseVersionRepository persists immutable case snapshots.
type Repository interface {
	Create(ctx context.Context, s *Simulation) error
	GetByID(ctx context.Context, tenantID, id string) (*Simulation, error)
	List(ctx context.Context, tenantID string) ([]*Simulation, error)
	Delete(ctx context.Context, tenantID, id string) error
	Update(ctx context.Context, s *Simulation) error
}

// CaseVersionRepository is the persistence port for CaseVersion.
type CaseVersionRepository interface {
	Create(ctx context.Context, version *CaseVersion) error
	List(ctx context.Context, tenantID, simulationID string) ([]*CaseVersion, error)
}
