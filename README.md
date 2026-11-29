<div align="center">
  <img src="assets/logo.svg" width="120" height="120" alt="cfd-forge logo" />
  <h1>cfd-forge</h1>
  <p><strong>跨行业 CFD 仿真平台</strong><br/>开源 · 本地优先 · 微核 + 插件</p>
  <p>浏览器工作台 + Go 本机控制面 + C++ 计算引擎<br/>算力与数据留在用户侧</p>
  <p>
    <img alt="License" src="https://img.shields.io/badge/License-Apache--2.0-F4D33B?style=flat-square&labelColor=141821" />
    <img alt="Status" src="https://img.shields.io/badge/Status-Initial%20Release-6254E8?style=flat-square&labelColor=141821" />
    <img alt="Engine" src="https://img.shields.io/badge/Engine-C%2B%2B17%20FVM-3157D5?style=flat-square&labelColor=141821" />
    <img alt="Workbench" src="https://img.shields.io/badge/Workbench-Browser%20%2B%20Go-0F7F47?style=flat-square&labelColor=141821" />
  </p>
  <p><a href="README.en.md">English</a> · <strong>简体中文</strong></p>
</div>

---

## 01 · 项目定位

cfd-forge 将几何/网格、FVM 数值核、物理模型、多物理耦合、行业算法包、作业编排、结果查看与验证诊断，收敛为可走查、可实现的 **L0–L7 分层架构**。

**它是什么**

- 一个开源 CFD 平台骨架：微核数值引擎 + 物理/行业插件 + 分区耦合框架 + 本地工作台。
- 一个本地优先的工程工具：浏览器连本机 `127.0.0.1` 上的 Go 服务，Go 服务拉起 C++ 引擎。
- 一套可插拔的行业方案：L4 物理模型、L5 多物理耦合、L6 行业包通过稳定 ABI 扩展。
- 一套可验证的研发底座：V&V、网格无关性、CPU/GPU 对照、诊断可观测与发布门禁。

**它不是什么**

- 不是商业 SaaS：不做对外多租户云售卖；Slurm / K8s 只是用户自建集群适配示例。
- 不是把求解器拆成微服务：时间步内是 MPI 紧耦合迭代，只分离控制面与计算面的失败域。
- 不是 OpenFOAM 发行版：OpenFOAM 仅作概念对照与迁移参考。
- 不是“界面即产品”：工作台是壳，求解在 C++ 引擎进程，整场数据不经过 gRPC / 事件流。

## 02 · 架构

| 层 | 职责 |
| --- | --- |
| **L7 工作流与交互控制** | Case Manager、Solver Driver、Parametric Engine、Monitor Bus、插件注册表、租户与鉴权 |
| **L6 行业算法** | 外流气动、叶轮机械、混合过程、动力燃烧、自定义包 |
| **L5 多物理耦合** | Coupler 框架、流–热、流–固、流–化/外部码 |
| **L4 物理模型库** | 流动基座、湍流/转捩、传热/辐射、多相/颗粒、组分/反应、本构/等效 |
| **L3 数值方法引擎** | 方程系统、FVM 离散、时间/压力耦合、BC/源项、自适应/稳定、线性求解适配 |
| **L2 几何网格与区域** | Geometry Kernel、Mesh Engine、Region/Zone、Motion/Overset |
| **L1 分布式计算与并行运行时** | MPI 分解、AMG/Krylov、GPU 钩子、检查点、向量化、作业内调度 |
| **L0 数据物性与 I/O** | Field、Material、I/O Fabric、Functional、函数数据 |
| **横切能力** | 工作台、SDK、Python/CLI/gRPC、V&V、诊断、用户侧集群、成品求解器 |

> 依赖方向：`L7 → L6 → L5 → L4 → L3 → L2 → L1 → L0`。禁止 `L3 → L6`、`L1 → L4`；插件只依赖已发布 ABI。

## 03 · 技术栈

| 部分 | 目标技术 | 当前状态 |
| --- | --- | --- |
| 工作台 | 浏览器页面（可包 Tauri/Electron），VTK.js 场显示 | 初版工作台已内置在 `web/` |
| 本机控制面 | Go，HTTP/gRPC，默认只监听 localhost | 初版 REST API 已实现；gRPC 未实现 |
| 计算引擎 | C++17，MPI-3，节点内 OpenMP / CUDA / HIP | 初版二维稳态扩散 FVM 已实现；RANS/MPI/GPU 未实现 |
| 数值路径 | FVM、SoA、PETSc + 可选 Hypre、ParMETIS/ParHIP 类分区 | 设计已定 |
| I/O | HDF5 工程交换、ADIOS2 大规模检查点，统一经 Fabric | 设计已定 |
| 插件 | C++ `.so` / `.dll`，manifest + ABI + 签名，`.cfpkg` 打包 | 元数据/启停 + C ABI + 示例插件；完整签名/打包未实现 |
| 脚本与 API | Python 3.10+（pybind11）、CLI、gRPC | REST + Python 客户端 + CLI 已实现；gRPC 未实现 |
| 部署 | 本机工作站，或用户自建 Slurm/K8s | 不做商业 SaaS |

## 04 · 设计原则

| 决策 | 结论 |
| --- | --- |
| 架构风格 | 微核计算引擎 + 插件（L4/L6）+ 分区耦合（L5）+ L7 编排 |
| 部署 | 控制面与计算面分离，独立失败域 |
| 线性代数 | PETSc 默认，可接 Hypre；不把自研全部 KSP 当 Day-1 |
| I/O | HDF5 做工程交换，ADIOS2 做大规模检查点，统一 Fabric |
| 耦合 | 首期进程内 Coupler，预留 preCICE/外置适配器位点 |
| 扩展门禁 | 千核弱扩展为发布门禁，万核为认证套件目标 |
| 商业边界 | 不做商业 SaaS 多租户；Slurm/K8s 仅社区示例 |

## 05 · 工作台

`web/` 内置一个轻量浏览器工作台，启动控制面后打开 `http://127.0.0.1:8787/` 即可使用。当前覆盖：

- 工程概览、模拟列表、新建/删除 Simulation；
- 作业提交、暂停/继续/取消/重启、实时残差与日志；
- 参数扫描创建与展开；
- 插件列表与启停；
- 租户 `X-Tenant-ID` 切换。

早期高保真原型仍保留在本地 `prototypes/`，不进入版本库；`web/` 是连接真实 API 的实现。

## 06 · 初版运行

初版包含：

- Go REST 控制面：Simulation / Job / ParameterSweep / Plugin
- 浏览器工作台：`web/`，直接调用同一套 REST API
- SQLite 默认存储，MySQL 仓储共用同一套接口（当前自动化测试覆盖 SQLite）
- C++17 二维稳态扩散 FVM 内核 + 插件体热源
- 外部引擎进程接入：`CFD_ENGINE_BIN`，支持暂停/继续/取消
- 未设置引擎时使用模拟 runner，便于无 C++ 工具链时体验
- Python 客户端与 CLI、请求 ID、租户隔离、CORS、统一错误信封

### 启动

需要 Go 1.22+：

```bash
go run ./cmd/cfdforge
```

默认监听 `127.0.0.1:8787`，SQLite 数据落在 `data/cfd-forge.db`。

```bash
curl http://127.0.0.1:8787/healthz
curl http://127.0.0.1:8787/api/v1/simulations
```

浏览器打开 `http://127.0.0.1:8787/` 使用工作台；CLI 使用：

```bash
python3 sdk/cli/cfdforge.py health
python3 sdk/cli/cfdforge.py simulations
```

### 配置

| 环境变量 | 默认值 / 说明 |
| --- | --- |
| `CFD_ADDR` | `127.0.0.1:8787` |
| `CFD_DB_DRIVER` | `sqlite` 或 `mysql` |
| `CFD_DB_DSN` | SQLite 默认 `file:data/cfd-forge.db?...`；MySQL 需显式提供 |
| `CFD_SEED_DEMO` | `true`：空库时写入 3 个示例 Simulation 与 5 个插件 |
| `CFD_ENGINE_BIN` | C++ 引擎可执行文件；为空时使用模拟 runner |
| `CFD_ENGINE_PLUGIN` | 可选源项插件动态库路径 |
| `CFD_ENGINE_MODEL_PLUGIN` | 可选物理模型插件动态库路径 |
| `CFD_ENGINE_MODE` | `diffusion` / `projection` / `simple` / `k-epsilon` / `sst` / `euler` / `energy` / `reacting`，默认 `diffusion` |
| `CFD_ENGINE_WORK_DIR` | 引擎输出根目录，默认 `data/jobs` |
| `CFD_ENGINE_NX` / `CFD_ENGINE_NY` | 引擎网格，默认 `40` |
| `CFD_ENGINE_TOL` | 引擎残差容差，默认 `1e-6` |

MySQL 示例：

```bash
CFD_DB_DRIVER=mysql \
CFD_DB_DSN='user:pass@tcp(127.0.0.1:3306)/cfd_forge?charset=utf8mb4' \
go run ./cmd/cfdforge
```

### 主要接口

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| `GET` | `/healthz` | 健康检查 |
| `GET/POST` | `/api/v1/simulations` | 列表 / 新建 Simulation |
| `GET/DELETE` | `/api/v1/simulations/{id}` | 查询 / 删除（有活动 Job 时拒绝） |
| `POST` | `/api/v1/simulations/{id}/jobs` | 提交 Job |
| `GET` | `/api/v1/jobs` | 作业列表，支持 `simulation_id`、`status`、`limit` |
| `GET` | `/api/v1/jobs/{id}` | 作业详情 |
| `POST` | `/api/v1/jobs/{id}/pause` | 暂停 |
| `POST` | `/api/v1/jobs/{id}/resume` | 继续 |
| `POST` | `/api/v1/jobs/{id}/cancel` | 取消 |
| `POST` | `/api/v1/jobs/{id}/restart` | 从终态 Job 重建 |
| `GET/POST` | `/api/v1/plugins` | 插件列表 / 注册 |
| `POST` | `/api/v1/plugins/{id}/enable` | 启用 |
| `POST` | `/api/v1/plugins/{id}/disable` | 禁用 |
| `GET/POST` | `/api/v1/parameter-sweeps` | 扫描列表 / 新建 |
| `POST` | `/api/v1/parameter-sweeps/{id}/run` | 展开设计点为 Job |

### 构建并接入 C++ 引擎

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

未设置 `CFD_ENGINE_BIN` 时使用模拟 runner；设置后每个 Job 会启动真实引擎进程，控制器解析 stdout 更新迭代与残差，并通过信号支持暂停/继续/取消。插件扩展名按平台可能是 `.so`、`.dylib` 或 `.dll`。

> 当前 C++ 内核是二维稳态扩散 FVM，用于打通控制面、进程、插件和结果链路；完整 RANS、MPI 与多物理仍在路线图中。所有接口默认使用租户 `t-aero`，可用 `X-Tenant-ID` 覆盖。

## 07 · 路线图

- [x] 框架设计：四轴、L0–L7、ADR
- [x] 概要设计：模块、接口、运行、数据结构、错误码
- [x] 详细设计：CF-L3 数值引擎契约与测试计划
- [x] 交互式工作台（`web/`）
- [x] Go 本机控制面初版：Simulation/Job/ParameterSweep/Plugin REST API
- [x] SQLite / MySQL 仓储与迁移
- [x] C++17 二维稳态扩散 FVM + 插件 ABI/示例插件
- [x] 外部引擎进程接入（暂停/继续/取消）
- [x] Python 客户端 / CLI
- [ ] 真实 RANS/FVM、MPI 分区与检查点重启
- [ ] C++ 引擎：FVM + RANS 基线 + MPI 分区
- [ ] I/O Fabric：HDF5 / ADIOS2 双后端
- [ ] 插件 SDK 与合同测试
- [ ] V&V 门禁与千核弱扩展 CI
- [ ] 用户侧 Slurm/K8s 适配器

> 下一步：把二维扩散核扩展为 RANS/FVM 基线，接 MPI 分区、检查点重启与完整 Case schema；随后补插件签名/打包、gRPC 与 V&V 门禁。

## 08 · 参与贡献

- 先开 Issue 对齐问题与设计边界，再提 PR；
- 插件与行业包不得修改 `core/` 公共头文件，只依赖 SDK 公布的 ABI；
- 不接受把平台改成商业 SaaS、微服务拆求解器或 OpenFOAM 内核产品化的方向；
- 文档、代码、提交信息可使用中文或英文。

Issue：<https://github.com/cgcodeboy/cfd-forge/issues>

## 09 · 许可证

本项目采用 [Apache License 2.0](LICENSE)。

<div align="center">
  <sub>cfd-forge · Apache-2.0 · Built for CFD engineers</sub>
</div>
