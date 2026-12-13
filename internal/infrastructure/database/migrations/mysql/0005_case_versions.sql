CREATE TABLE IF NOT EXISTS simulation_case_versions (
	id VARCHAR(64) NOT NULL PRIMARY KEY,
	tenant_id VARCHAR(64) NOT NULL,
	simulation_id VARCHAR(64) NOT NULL,
	version INTEGER NOT NULL,
	case_json TEXT NOT NULL,
	created_at BIGINT NOT NULL,
	KEY idx_case_versions_sim (tenant_id, simulation_id, version)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
