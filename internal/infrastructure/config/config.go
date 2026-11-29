// Package config loads process configuration from environment variables.
package config

import (
	"errors"
	"os"
	"strconv"
)

const (
	DriverSQLite = "sqlite"
	DriverMySQL  = "mysql"

	defaultAddr = "127.0.0.1:8787"
	defaultDSN  = "file:data/cfd-forge.db?_pragma=busy_timeout(5000)&_pragma=journal_mode(WAL)&_pragma=foreign_keys(1)"
)

// Config is the runtime configuration for the control plane.
type Config struct {
	Addr     string
	DBDriver string
	DBDSN    string
	SeedDemo bool

	EngineBin         string
	EnginePlugin      string
	EngineModelPlugin string
	EngineMode        string
	EngineWorkDir     string
	EngineTolerance   float64
	EngineNX          int
	EngineNY          int
}

// Load reads configuration from the environment and validates it.
func Load() (Config, error) {
	cfg := Config{
		Addr:              envOr("CFD_ADDR", defaultAddr),
		DBDriver:          envOr("CFD_DB_DRIVER", DriverSQLite),
		DBDSN:             os.Getenv("CFD_DB_DSN"),
		SeedDemo:          true,
		EngineBin:         os.Getenv("CFD_ENGINE_BIN"),
		EnginePlugin:      os.Getenv("CFD_ENGINE_PLUGIN"),
		EngineModelPlugin: os.Getenv("CFD_ENGINE_MODEL_PLUGIN"),
		EngineMode:        envOr("CFD_ENGINE_MODE", "diffusion"),
		EngineWorkDir:     envOr("CFD_ENGINE_WORK_DIR", "data/jobs"),
		EngineTolerance:   1e-6,
		EngineNX:          40,
		EngineNY:          40,
	}
	if cfg.DBDSN == "" {
		if cfg.DBDriver == DriverSQLite {
			cfg.DBDSN = defaultDSN
		} else {
			return Config{}, errors.New("CFD_DB_DSN is required for mysql")
		}
	}
	if raw := os.Getenv("CFD_SEED_DEMO"); raw != "" {
		seed, err := strconv.ParseBool(raw)
		if err != nil {
			return Config{}, errors.New("CFD_SEED_DEMO must be true or false")
		}
		cfg.SeedDemo = seed
	}
	switch cfg.DBDriver {
	case DriverSQLite, DriverMySQL:
	default:
		return Config{}, errors.New("CFD_DB_DRIVER must be sqlite or mysql")
	}
	switch cfg.EngineMode {
	case "diffusion", "projection", "simple", "k-epsilon", "sst", "euler", "energy", "reacting":
	default:
		return Config{}, errors.New("CFD_ENGINE_MODE must be diffusion, projection, simple, k-epsilon, sst, euler, energy or reacting")
	}
	if raw := os.Getenv("CFD_ENGINE_TOL"); raw != "" {
		tolerance, err := strconv.ParseFloat(raw, 64)
		if err != nil || tolerance <= 0 {
			return Config{}, errors.New("CFD_ENGINE_TOL must be a positive number")
		}
		cfg.EngineTolerance = tolerance
	}
	if raw := os.Getenv("CFD_ENGINE_NX"); raw != "" {
		nx, err := strconv.Atoi(raw)
		if err != nil || nx < 2 {
			return Config{}, errors.New("CFD_ENGINE_NX must be at least 2")
		}
		cfg.EngineNX = nx
	}
	if raw := os.Getenv("CFD_ENGINE_NY"); raw != "" {
		ny, err := strconv.Atoi(raw)
		if err != nil || ny < 2 {
			return Config{}, errors.New("CFD_ENGINE_NY must be at least 2")
		}
		cfg.EngineNY = ny
	}
	return cfg, nil
}

func envOr(key, fallback string) string {
	if value := os.Getenv(key); value != "" {
		return value
	}
	return fallback
}
