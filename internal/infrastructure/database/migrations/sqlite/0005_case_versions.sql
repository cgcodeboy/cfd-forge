CREATE TABLE IF NOT EXISTS simulation_case_versions (
	id VARCHAR(64) NOT NULL PRIMARY KEY,
	tenant_id VARCHAR(64) NOT NULL,
	simulation_id VARCHAR(64) NOT NULL,
	version INTEGER NOT NULL,
	case_json TEXT NOT NULL,
	created_at BIGINT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_case_versions_sim ON simulation_case_versions (tenant_id, simulation_id, version);
