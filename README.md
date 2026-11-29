<div align="center">
  <img src="assets/logo.svg" width="120" height="120" alt="cfd-forge logo" />
  <h1>cfd-forge</h1>
  <p><strong>跨行业 CFD 仿真平台</strong><br/>开源 · 本地优先 · 微核 + 插件</p>
  <p>浏览器工作台 + Go 本机控制面 + C++/MPI 计算引擎<br/>算力与数据留在用户侧</p>
  <p>
    <img alt="License" src="https://img.shields.io/badge/License-Apache--2.0-F4D33B?style=flat-square&labelColor=141821" />
    <img alt="Status" src="https://img.shields.io/badge/Status-Design%20%2B%20Prototype-6254E8?style=flat-square&labelColor=141821" />
    <img alt="Engine" src="https://img.shields.io/badge/Engine-C%2B%2B17%20%2F%20MPI-3157D5?style=flat-square&labelColor=141821" />
    <img alt="Workbench" src="https://img.shields.io/badge/Workbench-Browser%20%2B%20Go-0F7F47?style=flat-square&labelColor=141821" />
  </p>
  <p><a href="README.en.md">English</a> · <strong>简体中文</strong></p>
</div>

---

> **仓库状态**：设计完成、工作台原型完成、计算引擎尚未实现。本仓库当前发布项目说明、图标与许可证；设计文档、原型与引擎代码将在整理后单独发布。**当前没有可运行的 CFD 求解器。**

## 01 · 项目定位

cfd-forge 将几何/网格、FVM 数值核、物理模型、多物理耦合、行业算法包、作业编排、结果查看与验证诊断，收敛为可走查、可实现的 **L0–L7 分层架构**。

**它是什么**

- 一个开源 CFD 平台骨架：微核数值引擎 + 物理/行业插件 + 分区耦合框架 + 本地工作台。
- 一个本地优先的工程工具：浏览器连本机 `127.0.0.1` 上的 Go 服务，Go 服务拉起 C++/MPI 引擎。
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
| 工作台 | 浏览器页面（可包 Tauri/Electron），VTK.js 场显示 | 交互原型完成，未随仓库发布 |
| 本机控制面 | Go，HTTP/gRPC，默认只监听 localhost | 设计已定，未实现 |
| 计算引擎 | C++17，MPI-3，节点内 OpenMP / CUDA / HIP | 设计已定，未实现 |
| 数值路径 | FVM、SoA、PETSc + 可选 Hypre、ParMETIS/ParHIP 类分区 | 设计已定 |
| I/O | HDF5 工程交换、ADIOS2 大规模检查点，统一经 Fabric | 设计已定 |
| 插件 | C++ `.so` / `.dll`，manifest + ABI + 签名，`.cfpkg` 打包 | 设计已定 |
| 脚本与 API | Python 3.10+（pybind11）、CLI、gRPC | 设计已定 |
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

## 05 · 工作台原型

已完成一个可交互的浏览器工作台原型，用于验证信息架构、状态语义与交互路径，覆盖：

- 模型树与几何 / 网格 / 物理 / 边界 / 求解设置；
- 作业提交、暂停/继续、取消、检查点重启；
- 参数扫描、残差与探针监视；
- 结果云图与导出、插件管理、SDK、V&V、诊断、租户隔离。

原型与设计文档暂未开源，整理后会单独发布；在此之前，本仓库不包含前端代码或演示页面。

## 06 · 路线图

- [x] 框架设计：四轴、L0–L7、ADR
- [x] 概要设计：模块、接口、运行、数据结构、错误码
- [x] 详细设计：CF-L3 数值引擎契约与测试计划
- [x] 交互式工作台原型（内部）
- [ ] Go 本机控制面：Case/Job/Campaign/Plugin/Monitor API
- [ ] C++ 引擎：FVM + RANS 基线 + MPI 分区
- [ ] I/O Fabric：HDF5 / ADIOS2 双后端
- [ ] 插件 SDK 与合同测试
- [ ] V&V 门禁与千核弱扩展 CI
- [ ] 用户侧 Slurm/K8s 适配器

> 下一步优先做 **Go 控制面 API + Case schema**，再让工作台从 mock 切到真实接口；随后才是 C++ FVM/RANS 基线。

## 07 · 参与贡献

- 先开 Issue 对齐问题与设计边界，再提 PR；
- 插件与行业包不得修改 `core/` 公共头文件，只依赖 SDK 公布的 ABI；
- 不接受把平台改成商业 SaaS、微服务拆求解器或 OpenFOAM 内核产品化的方向；
- 文档、代码、提交信息可使用中文或英文。

Issue：<https://github.com/cgcodeboy/cfd-forge/issues>

## 08 · 许可证

本项目采用 [Apache License 2.0](LICENSE)。

<div align="center">
  <sub>cfd-forge · Apache-2.0 · Built for CFD engineers</sub>
</div>
