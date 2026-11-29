<div align="center">
  <img src="assets/logo.svg" width="120" height="120" alt="cfd-forge logo" />
  <h1>cfd-forge</h1>
  <p><strong>Cross-industry CFD platform</strong><br/>Open source · Local-first · Microkernel + plugins</p>
  <p>Browser workbench + local Go control plane + C++/MPI compute engine<br/>Compute and data stay on the user side</p>
  <p>
    <img alt="License" src="https://img.shields.io/badge/License-Apache--2.0-F4D33B?style=flat-square&labelColor=141821" />
    <img alt="Status" src="https://img.shields.io/badge/Status-Design%20%2B%20Prototype-6254E8?style=flat-square&labelColor=141821" />
    <img alt="Engine" src="https://img.shields.io/badge/Engine-C%2B%2B17%20%2F%20MPI-3157D5?style=flat-square&labelColor=141821" />
    <img alt="Workbench" src="https://img.shields.io/badge/Workbench-Browser%20%2B%20Go-0F7F47?style=flat-square&labelColor=141821" />
  </p>
  <p><a href="README.md">简体中文</a> · <strong>English</strong></p>
</div>

---

> **Repository status:** the initial release includes a Go control plane, browser workbench, SQLite/MySQL repositories, a C++17 2D steady diffusion FVM kernel, a plugin ABI with a sample plugin, and a Python/CLI client. It is not a complete CFD solver; RANS, multiphysics and the full L0–L7 scope remain on the roadmap.

## 01 · Positioning

cfd-forge brings geometry/meshing, an FVM numerical core, physics models, multiphysics coupling, industry packages, job orchestration, result inspection, verification and diagnostics into one reviewable **L0–L7 architecture**.

**What it is**

- An open-source CFD platform skeleton: microkernel numerical engine + physics/industry plugins + partitioned coupling + local workbench.
- A local-first engineering tool: the browser talks to a Go service on `127.0.0.1`, which launches the C++/MPI engine.
- A pluggable industry stack: L4 physics models, L5 multiphysics coupling and L6 packages extend through a stable ABI.
- A verifiable engineering base: V&V, mesh independence, CPU/GPU comparison, diagnostics and release gates.

**What it is not**

- Not a commercial SaaS: no multi-tenant cloud offering; Slurm/K8s are adapters for user-owned clusters.
- Not a microservice split of the solver: the time-step loop is tightly coupled MPI; only control and compute planes are separated into different failure domains.
- Not an OpenFOAM distribution: OpenFOAM is a reference for concepts and migration, not the product kernel.
- Not "UI as the product": the workbench is a shell; solving happens in the C++ engine, and full fields never travel over gRPC or the event bus.

## 02 · Architecture

| Layer | Responsibility |
| --- | --- |
| **L7 Workflow & interaction** | Case Manager, Solver Driver, Parametric Engine, Monitor Bus, Plugin Registry, Tenant & Auth |
| **L6 Industry algorithms** | External aerodynamics, turbomachinery, mixing, combustion, custom packages |
| **L5 Multiphysics coupling** | Coupler framework, fluid–thermal, fluid–structure, fluid–chemistry/external code |
| **L4 Physics models** | Flow base, turbulence/transition, heat/radiation, multiphase/particles, species/reaction, constitutive |
| **L3 Numerical engine** | Equation system, FVM discretization, time/pressure coupling, BC/source framework, adaptivity, linear-solve adapter |
| **L2 Geometry, mesh & regions** | Geometry kernel, mesh engine, Region/Zone, motion/overset |
| **L1 Distributed runtime** | MPI decomposition, AMG/Krylov, GPU hooks, checkpointing, vectorization, in-job scheduling |
| **L0 Data, materials & I/O** | Field, Material, I/O Fabric, Functional, function data |
| **Cross-cutting** | Workbench, SDK, Python/CLI/gRPC, V&V, diagnostics, user clusters, official solvers |

> Dependency direction: `L7 → L6 → L5 → L4 → L3 → L2 → L1 → L0`. `L3 → L6` and `L1 → L4` are forbidden; plugins depend only on published ABI.

## 03 · Technology stack

| Part | Target technology | Status |
| --- | --- | --- |
| Workbench | Browser page (optional Tauri/Electron shell), VTK.js field views | Initial workbench embedded in `web/` |
| Local control plane | Go, HTTP/gRPC, localhost-only by default | Initial REST API implemented; gRPC not implemented |
| Compute engine | C++17, MPI-3, OpenMP / CUDA / HIP on nodes | Initial 2D steady diffusion FVM; RANS/MPI/GPU not implemented |
| Numerical path | FVM, SoA, PETSc + optional Hypre, ParMETIS/ParHIP-class partitioning | Design fixed |
| I/O | HDF5 for engineering exchange, ADIOS2 for large checkpoints, through Fabric | Design fixed |
| Plugins | C++ `.so` / `.dll`, manifest + ABI + signature, `.cfpkg` packaging | Metadata/enable state, C ABI and sample plugin; full signing/packaging pending |
| Scripting & APIs | Python 3.10+ (pybind11), CLI, gRPC | REST, Python client and CLI implemented; gRPC not implemented |
| Deployment | Local workstation or user-owned Slurm/K8s | No commercial SaaS |

## 04 · Design principles

| Decision | Conclusion |
| --- | --- |
| Architecture style | Microkernel engine + plugins (L4/L6) + partitioned coupling (L5) + L7 orchestration |
| Deployment | Separate control and compute planes, independent failure domains |
| Linear algebra | PETSc by default, optional Hypre; not all KSPs self-built on day one |
| I/O | HDF5 for engineering exchange, ADIOS2 for large checkpoints, unified Fabric |
| Coupling | In-process coupler first, with a preCICE/external-adapter seam reserved |
| Scale gate | 1k-core weak scaling as release gate; 10k cores as certified roadmap target |
| Commercial boundary | No commercial multi-tenant SaaS; Slurm/K8s are community examples |

## 05 · Workbench

A lightweight browser workbench is embedded in `web/`; open `http://127.0.0.1:8787/` after starting the control plane. It covers:

- project overview, simulation list, create/delete simulation;
- job submission, pause/resume/cancel/restart, live residual and logs;
- parameter-sweep creation and expansion;
- plugin listing and enable/disable;
- tenant switching through `X-Tenant-ID`.

The earlier high-fidelity prototype remains local in `prototypes/` and is not committed; `web/` is the implementation backed by the real API.

## 06 · Initial version

The initial slice includes:

- Go REST control plane: Simulation / Job / ParameterSweep / Plugin
- Browser workbench in `web/`, backed by the same REST API
- SQLite by default, with MySQL repositories behind the same interfaces (automated tests currently cover SQLite)
- C++17 2D steady diffusion FVM kernel with a plugin heat source
- External engine process integration through `CFD_ENGINE_BIN`, with pause/resume/cancel
- Simulated runner fallback when no C++ toolchain/binary is configured
- Python client and CLI, request IDs, tenant scoping, CORS and a stable error envelope

### Run

Go 1.22+:

```bash
go run ./cmd/cfdforge
```

It listens on `127.0.0.1:8787` by default and stores SQLite data in `data/cfd-forge.db`.

```bash
curl http://127.0.0.1:8787/healthz
curl http://127.0.0.1:8787/api/v1/simulations
```

Open `http://127.0.0.1:8787/` for the browser workbench, or use the CLI:

```bash
python3 sdk/cli/cfdforge.py health
python3 sdk/cli/cfdforge.py simulations
```

### Configuration

| Variable | Default / meaning |
| --- | --- |
| `CFD_ADDR` | `127.0.0.1:8787` |
| `CFD_DB_DRIVER` | `sqlite` or `mysql` |
| `CFD_DB_DSN` | SQLite defaults to `file:data/cfd-forge.db?...`; MySQL requires an explicit DSN |
| `CFD_SEED_DEMO` | `true`: seed 3 simulations and 5 plugins into an empty database |
| `CFD_ENGINE_BIN` | C++ engine executable; empty selects the simulated runner |
| `CFD_ENGINE_PLUGIN` | Optional plugin shared-library path |
| `CFD_ENGINE_WORK_DIR` | Engine output root, default `data/jobs` |
| `CFD_ENGINE_NX` / `CFD_ENGINE_NY` | Engine grid, default `40` |
| `CFD_ENGINE_TOL` | Engine residual tolerance, default `1e-6` |

MySQL example:

```bash
CFD_DB_DRIVER=mysql \
CFD_DB_DSN='user:pass@tcp(127.0.0.1:3306)/cfd_forge?charset=utf8mb4' \
go run ./cmd/cfdforge
```

### Main endpoints

| Method | Path | Purpose |
| --- | --- | --- |
| `GET` | `/healthz` | Health check |
| `GET/POST` | `/api/v1/simulations` | List / create simulations |
| `GET/DELETE` | `/api/v1/simulations/{id}` | Read / delete (blocked by active jobs) |
| `POST` | `/api/v1/simulations/{id}/jobs` | Submit a job |
| `GET` | `/api/v1/jobs` | List jobs; supports `simulation_id`, `status`, `limit` |
| `GET` | `/api/v1/jobs/{id}` | Job details |
| `POST` | `/api/v1/jobs/{id}/pause` | Pause |
| `POST` | `/api/v1/jobs/{id}/resume` | Resume |
| `POST` | `/api/v1/jobs/{id}/cancel` | Cancel |
| `POST` | `/api/v1/jobs/{id}/restart` | Recreate a terminal job |
| `GET/POST` | `/api/v1/plugins` | List / register plugins |
| `POST` | `/api/v1/plugins/{id}/enable` | Enable |
| `POST` | `/api/v1/plugins/{id}/disable` | Disable |
| `GET/POST` | `/api/v1/parameter-sweeps` | List / create sweeps |
| `POST` | `/api/v1/parameter-sweeps/{id}/run` | Expand design points into jobs |

### Build and connect the C++ engine

```bash
cmake -S engine -B build/engine -DCMAKE_BUILD_TYPE=Release
cmake --build build/engine -j
ctest --test-dir build/engine --output-on-failure

cmake -S plugins -B build/plugins -DCMAKE_BUILD_TYPE=Release
cmake --build build/plugins -j
```

```bash
CFD_ENGINE_BIN=build/engine/apps/engine/cfdforge_engine \
CFD_ENGINE_PLUGIN=build/plugins/lib/heat_source.so \
CFD_ENGINE_WORK_DIR=build/jobs \
go run ./cmd/cfdforge
```

Without `CFD_ENGINE_BIN`, the simulated runner is used. With it, each job launches a real engine process; the controller parses stdout for iterations/residual and uses signals for pause/resume/cancel. Plugin suffixes vary by platform (`.so`, `.dylib`, `.dll`).

> The current C++ kernel is a 2D steady diffusion FVM used to connect the control plane, process lifecycle, plugin ABI and outputs. Full RANS, MPI and multiphysics remain on the roadmap. Requests default to tenant `t-aero`; override with `X-Tenant-ID`.

## 07 · Roadmap

- [x] Framework design: four axes, L0–L7, ADRs
- [x] Outline design: modules, interfaces, runtime, data structures, error codes
- [x] Detailed design: CF-L3 numerical engine contracts and test plan
- [x] Interactive workbench (`web/`)
- [x] Initial Go control plane: Simulation/Job/ParameterSweep/Plugin REST API
- [x] SQLite / MySQL repositories and migrations
- [x] C++17 2D steady diffusion FVM + plugin ABI/sample plugin
- [x] External engine process integration (pause/resume/cancel)
- [x] Python client / CLI
- [ ] Real RANS/FVM, MPI partitioning and checkpoint restart
- [ ] C++ engine: FVM + RANS baseline + MPI partitioning
- [ ] I/O Fabric: HDF5 / ADIOS2 backends
- [ ] Plugin SDK and contract tests
- [ ] V&V gates and 1k-core weak-scaling CI
- [ ] User-side Slurm/K8s adapters

> Next: evolve the 2D diffusion kernel into the RANS/FVM baseline, add MPI partitioning, checkpoint restart and full Case schema validation; then add plugin signing/packaging, gRPC and V&V gates.

## 08 · Contributing

- Open an issue first to align on the problem and design boundary, then send a PR;
- Plugins and industry packages must not modify public headers under `core/`; depend only on the published SDK ABI;
- Directions that turn the platform into a commercial SaaS, split the solver into microservices, or productize OpenFOAM as the kernel are out of scope;
- Documentation, code and commit messages may be in Chinese or English.

Issues: <https://github.com/cgcodeboy/cfd-forge/issues>

## 09 · License

Licensed under the [Apache License 2.0](LICENSE).

<div align="center">
  <sub>cfd-forge · Apache-2.0 · Built for CFD engineers</sub>
</div>
