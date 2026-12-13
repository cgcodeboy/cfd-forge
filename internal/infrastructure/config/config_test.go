package config

import "testing"

func clearEnv(t *testing.T) {
	t.Helper()
	for _, key := range []string{"CFD_ADDR", "CFD_DB_DRIVER", "CFD_DB_DSN", "CFD_SEED_DEMO", "CFD_ENGINE_BIN", "CFD_ENGINE_PLUGIN", "CFD_ENGINE_MODEL_PLUGIN", "CFD_ENGINE_MODE", "CFD_ENGINE_WORK_DIR", "CFD_ENGINE_TOL", "CFD_ENGINE_NX", "CFD_ENGINE_NY"} {
		t.Setenv(key, "")
	}
}

func TestLoadDefaults(t *testing.T) {
	clearEnv(t)
	cfg, err := Load()
	if err != nil {
		t.Fatal(err)
	}
	if cfg.Addr != defaultAddr || cfg.DBDriver != DriverSQLite || cfg.DBDSN != defaultDSN {
		t.Fatalf("unexpected defaults: %+v", cfg)
	}
	if !cfg.SeedDemo || cfg.EngineMode != "diffusion" || cfg.EngineTolerance != 1e-6 || cfg.EngineNX != 40 || cfg.EngineNY != 40 {
		t.Fatalf("unexpected defaults: %+v", cfg)
	}
}

func TestLoadOverrides(t *testing.T) {
	clearEnv(t)
	t.Setenv("CFD_ADDR", "0.0.0.0:9999")
	t.Setenv("CFD_DB_DRIVER", "mysql")
	t.Setenv("CFD_DB_DSN", "user:pass@tcp(localhost)/db")
	t.Setenv("CFD_SEED_DEMO", "false")
	t.Setenv("CFD_ENGINE_MODE", "sst")
	t.Setenv("CFD_ENGINE_TOL", "1e-8")
	t.Setenv("CFD_ENGINE_NX", "64")
	t.Setenv("CFD_ENGINE_NY", "32")
	cfg, err := Load()
	if err != nil {
		t.Fatal(err)
	}
	if cfg.Addr != "0.0.0.0:9999" || cfg.DBDriver != "mysql" || cfg.SeedDemo || cfg.EngineMode != "sst" {
		t.Fatalf("unexpected overrides: %+v", cfg)
	}
	if cfg.EngineTolerance != 1e-8 || cfg.EngineNX != 64 || cfg.EngineNY != 32 {
		t.Fatalf("unexpected engine overrides: %+v", cfg)
	}
}

func TestLoadErrors(t *testing.T) {
	cases := []struct {
		key, value string
	}{
		{"CFD_DB_DRIVER", "postgres"},
		{"CFD_DB_DRIVER", "mysql"},
		{"CFD_SEED_DEMO", "maybe"},
		{"CFD_ENGINE_MODE", "unknown"},
		{"CFD_ENGINE_TOL", "0"},
		{"CFD_ENGINE_TOL", "not-a-number"},
		{"CFD_ENGINE_NX", "1"},
		{"CFD_ENGINE_NY", "x"},
	}
	for _, tc := range cases {
		t.Run(tc.key+"="+tc.value, func(t *testing.T) {
			clearEnv(t)
			t.Setenv(tc.key, tc.value)
			if _, err := Load(); err == nil {
				t.Fatalf("expected error for %s=%s", tc.key, tc.value)
			}
		})
	}
}
