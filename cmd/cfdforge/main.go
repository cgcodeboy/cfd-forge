package main

import (
	"context"
	"database/sql"
	"errors"
	"fmt"
	"log/slog"
	"net/http"
	"os"
	"os/signal"
	"syscall"
	"time"

	"github.com/cgcodeboy/cfd-forge/api"
	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	sweepapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
	pluginapp "github.com/cgcodeboy/cfd-forge/internal/application/plugin"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/config"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database/mysql"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/database/sqlite"
	"github.com/cgcodeboy/cfd-forge/internal/infrastructure/engine"
	"github.com/cgcodeboy/cfd-forge/web"
)

func main() {
	if err := run(); err != nil {
		slog.Error("cfd-forge stopped", "error", err)
		os.Exit(1)
	}
}

func run() error {
	logger := slog.New(slog.NewTextHandler(os.Stdout, &slog.HandlerOptions{Level: slog.LevelInfo}))
	slog.SetDefault(logger)

	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer stop()

	cfg, err := config.Load()
	if err != nil {
		return fmt.Errorf("load config: %w", err)
	}

	db, err := openDatabase(cfg)
	if err != nil {
		return err
	}
	defer db.Close()

	if err := database.Migrate(ctx, db, cfg.DBDriver); err != nil {
		return fmt.Errorf("migrate database: %w", err)
	}
	repos := database.NewRepositories(db)
	uow := database.NewUnitOfWork(db)
	if cfg.SeedDemo {
		if err := database.SeedDemo(ctx, repos); err != nil {
			return fmt.Errorf("seed demo data: %w", err)
		}
	}

	simulations := simapp.New(repos, uow)
	jobs := jobapp.New(repos, uow)
	sweeps := sweepapp.New(repos, uow)
	plugins := pluginapp.New(repos, uow)

	var runner engine.Runner
	if cfg.EngineBin != "" {
		runner = engine.NewProcessRunner(repos.Jobs, engine.ProcessConfig{
			Binary:      cfg.EngineBin,
			Plugin:      cfg.EnginePlugin,
			ModelPlugin: cfg.EngineModelPlugin,
			Mode:        cfg.EngineMode,
			WorkDir:     cfg.EngineWorkDir,
			Tolerance:   cfg.EngineTolerance,
			NX:          cfg.EngineNX,
			NY:          cfg.EngineNY,
		}, logger)
		logger.Info("engine runner enabled", "binary", cfg.EngineBin, "plugin", cfg.EnginePlugin)
	} else {
		runner = engine.NewSimulatedRunner(repos.Jobs, logger)
		logger.Info("simulated runner enabled; set CFD_ENGINE_BIN to use the C++ engine")
	}
	go runner.Run(ctx)

	server := api.New(cfg.Addr, api.Dependencies{
		Simulations: simulations,
		Jobs:        jobs,
		Sweeps:      sweeps,
		Plugins:     plugins,
		Industry:    industry.DefaultRegistry(),
		Web:         web.Handler(),
	}, logger)

	serverErr := make(chan error, 1)
	go func() { serverErr <- server.Start() }()

	select {
	case <-ctx.Done():
		logger.Info("shutdown requested")
		shutdownCtx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
		defer cancel()
		if err := server.Shutdown(shutdownCtx); err != nil {
			return fmt.Errorf("shutdown http server: %w", err)
		}
		return nil
	case err := <-serverErr:
		if errors.Is(err, http.ErrServerClosed) {
			return nil
		}
		return fmt.Errorf("http server: %w", err)
	}
}

func openDatabase(cfg config.Config) (*sql.DB, error) {
	switch cfg.DBDriver {
	case config.DriverSQLite:
		db, err := sqlite.Open(cfg.DBDSN)
		if err != nil {
			return nil, fmt.Errorf("open sqlite: %w", err)
		}
		return db, nil
	case config.DriverMySQL:
		db, err := mysql.Open(cfg.DBDSN)
		if err != nil {
			return nil, fmt.Errorf("open mysql: %w", err)
		}
		return db, nil
	default:
		return nil, fmt.Errorf("unsupported database driver %q", cfg.DBDriver)
	}
}
