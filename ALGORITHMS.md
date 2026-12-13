# 算法实现矩阵

状态说明：

- ✅ 已实现，可编译、可运行、有单元测试
- 🟡 参考实现/部分接入；能力边界已注明
- ⬜ 未实现
- ⛔ 依赖当前环境不可用的第三方库

本文件是工程状态，不是工业认证声明。所有 ✅ 项均为参考实现，尚未完成网格无关性、实验数据或工业 Case 验证。测试组织与覆盖范围见 `TESTING.md`；需求覆盖矩阵见 `MODULE_REQUIREMENTS.md`，缺口见 `MODULE_GAPS.md`。

## L1 线性代数与并行

| 算法 | 状态 | 入口/说明 |
| --- | --- | --- |
| CSR 稀疏矩阵 | ✅ | `algorithms/linalg/csr.hpp` |
| Jacobi | ✅ | `algorithms/linalg/iterative.cpp` |
| SOR | ✅ | 同上 |
| CG | ✅ | 同上 |
| BiCGStab | ✅ | 同上 |
| GMRES | ✅ | 同上 |
| ILU(0) | ✅ | `csr.cpp` |
| 几何多重网格 V-cycle | ✅ | `linalg/multigrid.cpp` |
| 聚合 AMG | ✅ | `linalg/amg.cpp` |
| Block/Greedy 分区 | 🟡 | `parallel/partition.cpp`；串行参考 |
| Halo 交换 | 🟡 | `parallel/partition.cpp`；串行最近邻参考 |
| MPI 分区/halo/全局归约 | ⛔ | 当前环境无 MPI，Homebrew 安装被沙箱阻止 |
| PETSc / Hypre | ⛔ | 当前环境无 PETSc/Hypre |
| GPU / SoA 后端 | ⬜ | 未实现 |

## L2 几何、网格、区域、运动

| 算法 | 状态 | 入口/说明 |
| --- | --- | --- |
| 结构化网格 | ✅ | `mesh/structured_mesh.hpp` |
| 网格质量指标 | 🟡 | `mesh/quality.hpp`；笛卡尔网格公式 |
| 刚体运动 | ✅ | `quality.hpp` |
| 6DOF 刚体 | ✅ | `mesh/motion.cpp` |
| 浸没边界惩罚力 | ✅ | `motion.cpp` |
| AMR 标记 | 🟡 | `mesh/amr.cpp` |
| AMR 双线性延拓/限制 | ✅ | `amr.cpp` |
| Overset 最近 donor/插值 | 🟡 | `mesh/overset.cpp`；无 hole cutting/多块生命周期 |
| 非正交修正 | 🟡 | `non_orthogonal.cpp` + `non_orthogonality/non_orthogonality_y` 的 x/y 面 deferred correction | 仍是简化斜切，未覆盖任意非正交网格 |
| CAD 修复/非结构网格/边界层 | ⬜ | 未实现 |
| 完整 Overset/Chimera | ⬜ | 未实现 |

## L3 数值内核

| 算法 | 状态 | 入口/说明 |
| --- | --- | --- |
| 稳态扩散 FVM | ✅ | `solver/diffusion_solver.cpp` |
| 对流-扩散标量装配 | ✅ | `fvm/scalar_equation.cpp` |
| Green-Gauss 梯度 | ✅ | `fvm/gradient.cpp` |
| 最小二乘梯度 | ✅ | `fvm/gradient.cpp` |
| Minmod / van Leer / Venkatakrishnan | ✅ | `fvm/limiter.hpp` |
| Upwind / Central / QUICK / MUSCL | ✅ | `fvm/convection.cpp` |
| Dirichlet / Neumann / Robin / Inlet / Outlet / Wall / Symmetry | ✅ | `mesh/boundary.hpp`、`fvm/scalar_equation.cpp` |
| Euler / BDF2 / Crank-Nicolson | ✅ | `fvm/transient_solver.cpp` |
| 压力投影 | ✅ | `flow/projection.cpp` |
| PISO-family 双压力修正 | ✅ | `projection.cpp`，`pressure_corrections=2` |
| Staggered SIMPLE | ✅ | `flow/simple.cpp` |
| 1D Euler HLLC | ✅ | `compressible/euler1d.cpp` |
| MUSCL + SSP-RK2 | ✅ | 同上 |
| 完整 2D/3D 可压缩 | ⬜ | 未实现 |
| 密度基 2D/3D | ⬜ | 未实现 |

## L4 物理模型

| 算法/模型 | 状态 | 入口/说明 |
| --- | --- | --- |
| Spalart-Allmaras 源项/涡粘 | 🟡 | `turbulence/models.hpp`；源项诊断，无独立求解器 |
| k-ε 涡粘与源项 | ✅ | `turbulence/models.hpp` |
| k-ε 双方程输运 | ✅ | `turbulence/k_epsilon.cpp` |
| SST 诊断/源项 | ✅ | `turbulence/models.hpp` |
| SST k-ω 输运 | ✅ | `turbulence/sst.cpp` |
| Smagorinsky LES | ✅ | `turbulence/models.hpp` |
| WALE LES | ✅ | 同上 |
| DES 长度尺度 | ✅ | 同上 |
| 壁面函数 | ✅ | 同上 |
| 代数转捩诊断 | ✅ | `turbulence/transition.cpp` |
| γ-Reθ 双方程输运 | 🟡 | `turbulence/transition_transport.cpp`；简化相关式 |
| 能量方程 | ✅ | `heat/energy.cpp` |
| P1 辐射 | ✅ | `radiation/p1.cpp` |
| DO 辐射 | ✅ | `radiation/do.cpp` |
| S2S 辐射 | ✅ | `radiation/s2s.cpp` |
| 辐射-能量耦合 | ✅ | `heat/radiation_energy.cpp` |
| VOF（含界面压缩） | ✅ | `multiphase/vof.cpp` |
| Euler-Euler 曳力源 | ✅ | `multiphase/euler_euler.cpp` |
| 两相 0D 动量交换 | ✅ | `multiphase/two_fluid.cpp` |
| Lagrange 颗粒 | ✅ | `multiphase/models.hpp` |
| CSF 表面张力 | ✅ | 同上 |
| 蒸发/破碎 | ✅ | 同上 |
| 幂律非牛顿 | ✅ | `materials/models.hpp` |
| Sutherland 粘性 | ✅ | 同上 |
| 多孔介质 | ✅ | 同上 |
| MRF/科氏力 | ✅ | 同上 |
| 详细化学反应/多组分机理 | ⬜ | 未实现；当前为单步 Arrhenius/EDC |
| flamelet 表插值 | ✅ | `combustion/models.hpp` |
| PSR 反应器 | ✅ | `combustion/reactor.cpp` |
| EDC-组分-能量耦合 | ✅ | `combustion/reacting.cpp` |
| 完整多相求解器（相分数+动量+压力） | ⬜ | 未实现 |

## L5 多物理耦合

| 算法 | 状态 | 入口/说明 |
| --- | --- | --- |
| nearest-projection | ✅ | `coupling/mapping.cpp` |
| RBF 映射（含常数保持） | ✅ | 同上 |
| Aitken 松弛 | ✅ | 同上 |
| CHT 串联热阻 | ✅ | 同上 |
| FSI 弹簧-质量 | ✅ | `coupling/fsi.cpp` |
| 6DOF 耦合接口 | ✅ | `mesh/motion.cpp` |
| 外部分区耦合循环 | ✅ | `coupling/external.cpp` |
| 完整 FSI/CHT 工业求解 | ⬜ | 未实现 |

## L6 行业解法包

| 模块 | 状态 | 说明 |
| --- | --- | --- |
| 外流气动包 | 🟡 | 元数据 + Case/API 模板 + KPI + 报告模板；无完整风洞流程 |
| 叶轮机械包 | 🟡 | 元数据 + Case/API 模板 + KPI + 报告模板；无旋转域流程 |
| 混合过程包 | 🟡 | 元数据 + Case/API 模板 + KPI + 报告模板；无搅拌模板 |
| 动力燃烧包 | 🟡 | 元数据 + Case/API 模板 + KPI + 报告模板；无喷雾燃烧模板 |
| 自定义包 | 🟡 | 扩展元数据；无 BC/Functional/报告钩子脚手架 |

## L7 / V&V

| 模块/算法 | 状态 | 入口/说明 |
| --- | --- | --- |
| Case Manager | 🟡 | 结构化 Case + 持久化 + 创建/更新 API（PUT /simulations/{id}/case）；缺完整重启/Case 版本历史 |
| Solver Driver | 🟡 | 引擎模式 + Job runner；Job 继承 Case 的 max_iterations/tolerance/mode，真实引擎使用 Job 的 tolerance/mode；缺通用外循环/重启 |
| Parametric Engine | 🟡 | 参数扫描 + DOE/Nelder-Mead；未与优化外环完整集成 |
| Monitor Bus | 🟡 | `GET /api/v1/jobs/{id}/events` SSE 推送 Job 快照；尚无探针/告警早停 |
| 全因子 DOE | ✅ | `optimization/doe.cpp` |
| Latin Hypercube | ✅ | 同上 |
| Nelder-Mead | ✅ | 同上 |
| MMS 源项 | ✅ | `verification/vv.cpp` |
| Richardson/GCI | ✅ | 同上 |
| Checklist/回归门禁 | ⬜ | 未实现 |

## L0 I/O

| 能力 | 状态 | 入口/说明 |
| --- | --- | --- |
| 二进制 checkpoint | ✅ | `io/checkpoint.cpp` |
| HDF5 | ⛔ | 当前环境无 HDF5，Homebrew 安装被沙箱阻止 |
| ADIOS2 | ⛔ | 当前环境无 ADIOS2 |
| 完整 field/parallel I/O | ⬜ | 未实现 |

## 插件与接入

| 能力 | 状态 | 入口/说明 |
| --- | --- | --- |
| 源项插件 C ABI | ✅ | `sdk/cpp/include/cfdforge/plugin/plugin.h` |
| 源项插件动态加载 | ✅ | `plugin/plugin_loader.cpp` |
| 物理模型插件 C ABI | ✅ | `sdk/cpp/include/cfdforge/plugin/model.h` |
| 模型插件加载 | ✅ | `plugin/model_loader.cpp` |
| 模型热导率注入 energy/reacting | ✅ | `engine/apps/engine/main.cpp` |
| 模型有效粘性注入 flow | 🟡 | 以代表应变取值，未逐单元调用 |
| 源项插件参与所有物理 | 🟡 | 当前只在扩散核使用 |
| 插件签名/`.cfpkg` 打包 | ✅ | `internal/application/plugin/package.go`；Ed25519 + SHA-256 |

## 测试基线

当前 CTest 共 63 个测试，覆盖：

- 线性求解器/ILU0/MG/AMG
- FVM 梯度/限制器/对流/边界/瞬态
- 投影/PISO/SIMPLE
- 1D Euler Sod
- k-ε/SST/转捩
- P1/DO/S2S/辐射-能量
- VOF/Euler-Euler/颗粒/两相
- PSR/EDC 反应
- 耦合/外部耦合/DOE/V&V/checkpoint
- 6DOF/AMR/Overset
- 源项/模型插件动态加载
- 引擎 CLI 模式（diffusion/simple/projection/k-epsilon/sst/euler/energy/reacting）
- 解析解/守恒/Dirichlet/MMS 收敛阶规格测试（扩散、Euler、静止投影、FVM）
- 引擎输出 field/summary 结构检查
- 需求驱动模块测试（限制器/边界/网格/AMR/Overset/辐射/材料/耦合）
- 需求缺口报告：`MODULE_GAPS.md`
