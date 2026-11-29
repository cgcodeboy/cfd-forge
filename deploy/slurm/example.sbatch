#!/bin/bash
# Example user-owned Slurm launch. cfd-forge does not ship a commercial scheduler.
#SBATCH --job-name=cfd-forge-engine
#SBATCH --nodes=1
#SBATCH --ntasks=64
#SBATCH --time=04:00:00

set -euo pipefail
ENGINE_BIN=${ENGINE_BIN:?set ENGINE_BIN to the cfdforge_engine executable}
JOB_ID=${1:?pass a cfd-forge job id}
srun "$ENGINE_BIN" --job-id "$JOB_ID" --nx 128 --ny 128 --max-iter 2000 --tol 1e-6 --output "./results/$JOB_ID"
