# cfd-forge

**Cross-industry CFD platform · open source · local-first · microkernel + plugins**

[![License: Apache-2.0](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)
**English** | [简体中文](README.md)

cfd-forge brings geometry/meshing, an FVM numerical core, physics models, multiphysics coupling, industry packages, job orchestration, result inspection, verification and diagnostics into one reviewable **L0–L7 architecture**.

The intended product is a **browser workbench + local Go control plane + C++/MPI compute engine**. Compute and data stay on the user's workstation or cluster. It is explicitly **not** a commercial multi-tenant SaaS.

> **Repository status:** this repository currently publishes only the project description and license. Design documents, the browser workbench prototype and the compute engine are still being reviewed/prepared internally and are not published here yet. **There is no runnable CFD solver in this repository.**

---

## What it is

- **An open-source CFD platform skeleton**: microkernel numerical engine + physics/industry plugins + partitioned coupling + local workbench.
- **A local-first engineering tool**: the browser page talks to a Go service on `127.0.0.1`; the Go service launches the C++/MPI engine; cases and results remain on user-side storage.
- **A pluggable industry stack**: L4 physics models, L5 multiphysics coupling, and L6 packages (external aerodynamics, turbomachinery, mixing, combustion, custom) extend through a stable ABI.
- **A verifiable engineering base**: V&V, mesh-independence studies, CPU/GPU comparison, diagnostics and release gates are part of the architecture from day one.

## What it is not

- **Not a commercial SaaS**: no multi-tenant cloud offering. Slurm/K8s are only adapters for user-owned clusters.
- **Not a microservice split of the solver**: the time-step loop is tightly coupled MPI; only the control plane and compute plane are separated into different failure domains.
- **Not an OpenFOAM distribution**: OpenFOAM is a reference for concepts and migration, not the product kernel.
- **Not "UI as the product"**: the workbench is a shell; solving happens in the C++ engine, and full fields never travel over gRPC or the event bus.

---

## Architecture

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

Dependency direction: `L7 → L6 → L5 → L4 → L3 → L2 → L1 → L0`. `L3 → L6` and `L1 → L4` are forbidden; plugins depend only on published ABI.

---

## Technology stack

| Part | Target technology | Status |
| --- | --- | --- |
| Workbench | Browser page (optional Tauri/Electron shell), VTK.js for fields | Interactive prototype done, not published here |
| Local control plane | Go, HTTP/gRPC, localhost-only by default | Designed, not implemented |
| Compute engine | C++17, MPI-3, OpenMP / CUDA / HIP on nodes | Designed, not implemented |
| Numerical path | FVM, SoA, PETSc + optional Hypre, ParMETIS/ParHIP-class partitioning | Design fixed |
| I/O | HDF5 for engineering exchange, ADIOS2 for large checkpoints, through Fabric | Design fixed |
| Plugins | C++ `.so` / `.dll`, manifest + ABI + signature, `.cfpkg` packaging | Design fixed |
| Scripting & APIs | Python 3.10+ (pybind11), CLI, gRPC | Design fixed |
| Deployment | Local workstation or user-owned Slurm/K8s | No commercial SaaS |

---

## Key decisions

| Decision | Conclusion |
| --- | --- |
| Architecture style | Microkernel engine + plugins (L4/L6) + partitioned coupling (L5) + L7 orchestration |
| Deployment | Separate control plane and compute plane, independent failure domains |
| Linear algebra | PETSc by default, optional Hypre; not all KSPs self-built on day one |
| I/O | HDF5 for engineering exchange, ADIOS2 for large checkpoints, unified Fabric |
| Coupling | In-process coupler first, with a preCICE/external-adapter seam reserved |
| License | Apache-2.0 |
| Scale gate | 1k-core weak scaling as release gate; 10k cores as certified roadmap target |
| Delivery | Browser workbench + Go(localhost) + C++ engine; users bring compute |
| Commercial boundary | No commercial multi-tenant SaaS; Slurm/K8s are community examples |

---

## Workbench prototype

An interactive browser workbench prototype has been completed to validate information architecture, state semantics and interaction paths. It covers:

- model tree and geometry / mesh / physics / boundary / solver setup;
- job submission, pause/resume, cancel and checkpoint restart;
- parametric campaigns, residual and probe monitoring;
- field results and export, plugin management, SDK, V&V, diagnostics, tenant isolation.

The prototype and design documents are not open-sourced yet; they will be published separately after cleanup. Until then, this repository contains no frontend code or demo page.

---

## Status and roadmap

- [x] Framework design: four axes, L0–L7, ADRs
- [x] Outline design: modules, interfaces, runtime, data structures, error codes
- [x] Detailed design: CF-L3 numerical engine contracts and test plan
- [x] Interactive workbench prototype (internal)
- [ ] Go local control plane: Case/Job/Campaign/Plugin/Monitor APIs
- [ ] C++ engine: FVM + RANS baseline + MPI partitioning
- [ ] I/O Fabric: HDF5 / ADIOS2 backends
- [ ] Plugin SDK and contract tests
- [ ] V&V gates and 1k-core weak-scaling CI
- [ ] User-side Slurm/K8s adapters

The next priority is the **Go control-plane API + Case schema**, then switching the workbench from mocks to real APIs; only after that comes the C++ FVM/RANS baseline.

---

## Contributing

- Open an issue first to align on the problem and design boundary, then send a PR;
- Plugins and industry packages must not modify public headers under `core/`; depend only on the published SDK ABI;
- Directions that turn the platform into a commercial SaaS, split the solver into microservices, or productize OpenFOAM as the kernel are out of scope;
- Documentation, code and commit messages may be in Chinese or English.

Issues: <https://github.com/cgcodeboy/cfd-forge/issues>

## License

Licensed under the [Apache License 2.0](LICENSE).
