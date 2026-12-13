// Package api exposes the local control-plane HTTP API.
package api

import (
	"context"
	"log/slog"
	"net/http"
	"time"

	"github.com/cgcodeboy/cfd-forge/api/middleware"
	jobapp "github.com/cgcodeboy/cfd-forge/internal/application/job"
	sweepapp "github.com/cgcodeboy/cfd-forge/internal/application/parametersweep"
	pluginapp "github.com/cgcodeboy/cfd-forge/internal/application/plugin"
	simapp "github.com/cgcodeboy/cfd-forge/internal/application/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/industry"
)

// Dependencies are the application services wired into the HTTP layer.
type Dependencies struct {
	Simulations *simapp.Service
	Jobs        *jobapp.Service
	Plugins     *pluginapp.Service
	Sweeps      *sweepapp.Service
	Industry    *industry.Registry
	Web         http.Handler
}

// Server owns the HTTP listener and middleware chain.
type Server struct {
	httpServer *http.Server
	logger     *slog.Logger
}

// New constructs an API server. The caller owns service dependencies.
func New(addr string, deps Dependencies, logger *slog.Logger) *Server {
	mux := http.NewServeMux()
	registerRoutes(mux, deps)

	var handler http.Handler = mux
	handler = middleware.Tenant(handler)
	handler = middleware.Recover(logger)(handler)
	handler = middleware.Logging(logger)(handler)
	handler = middleware.RequestID(handler)
	handler = middleware.CORS(handler)

	return &Server{
		httpServer: &http.Server{
			Addr:              addr,
			Handler:           handler,
			ReadHeaderTimeout: 5 * time.Second,
			ReadTimeout:       30 * time.Second,
			WriteTimeout:      30 * time.Second,
			IdleTimeout:       60 * time.Second,
		},
		logger: logger,
	}
}

// Handler exposes the configured middleware and route chain.
func (s *Server) Handler() http.Handler {
	return s.httpServer.Handler
}

// Start blocks until the listener stops.
func (s *Server) Start() error {
	s.logger.Info("http server listening", "addr", s.httpServer.Addr)
	return s.httpServer.ListenAndServe()
}

// Shutdown gracefully stops the HTTP server.
func (s *Server) Shutdown(ctx context.Context) error {
	return s.httpServer.Shutdown(ctx)
}
