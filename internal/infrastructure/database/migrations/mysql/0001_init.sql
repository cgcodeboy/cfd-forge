CREATE TABLE IF NOT EXISTS simulations (
	id VARCHAR(64) NOT NULL PRIMARY KEY,
	tenant_id VARCHAR(64) NOT NULL,
	name VARCHAR(200) NOT NULL,
	pack VARCHAR(64) NOT NULL,
	mesh VARCHAR(100) NOT NULL,
	cores INTEGER NOT NULL,
	backend VARCHAR(16) NOT NULL,
	status VARCHAR(32) NOT NULL,
	version INTEGER NOT NULL,
	created_at BIGINT NOT NULL,
	updated_at BIGINT NOT NULL,
	KEY idx_simulations_tenant (tenant_id, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS jobs (
	id VARCHAR(64) NOT NULL PRIMARY KEY,
	tenant_id VARCHAR(64) NOT NULL,
	simulation_id VARCHAR(64) NOT NULL,
	simulation_name VARCHAR(200) NOT NULL,
	status VARCHAR(32) NOT NULL,
	progress INTEGER NOT NULL,
	iterations INTEGER NOT NULL,
	max_iterations INTEGER NOT NULL,
	residual DOUBLE NOT NULL,
	message VARCHAR(500) NOT NULL,
	logs TEXT NOT NULL,
	restart_of VARCHAR(64) NOT NULL,
	created_at BIGINT NOT NULL,
	updated_at BIGINT NOT NULL,
	started_at BIGINT NOT NULL,
	finished_at BIGINT NOT NULL,
	KEY idx_jobs_tenant (tenant_id, created_at),
	KEY idx_jobs_simulation (simulation_id, created_at),
	KEY idx_jobs_status (status, updated_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS parameter_sweeps (
	id VARCHAR(64) NOT NULL PRIMARY KEY,
	tenant_id VARCHAR(64) NOT NULL,
	simulation_id VARCHAR(64) NOT NULL,
	name VARCHAR(200) NOT NULL,
	parameter VARCHAR(64) NOT NULL,
	values_json TEXT NOT NULL,
	job_ids_json TEXT NOT NULL,
	status VARCHAR(32) NOT NULL,
	created_at BIGINT NOT NULL,
	KEY idx_sweeps_tenant (tenant_id, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS plugins (
	id VARCHAR(64) NOT NULL PRIMARY KEY,
	name VARCHAR(200) NOT NULL,
	version VARCHAR(32) NOT NULL,
	layer VARCHAR(16) NOT NULL,
	abi VARCHAR(16) NOT NULL,
	enabled TINYINT NOT NULL,
	signed TINYINT NOT NULL,
	description TEXT NOT NULL,
	created_at BIGINT NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
