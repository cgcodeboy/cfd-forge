# 模块需求覆盖矩阵

本表按**业界 CFD 常见需求**检查模块能力，不按现有函数反推断言。

状态：

- **PASS**：有独立需求用例，当前通过。
- **PARTIAL**：能跑，但只覆盖简化模型或定性行为，不能视为工业级完成。
- **GAP**：需求存在，但模块没有实现或没有可验证能力。
- **BLOCKED**：依赖当前环境不可用的第三方库。

## L1 线性代数/并行

| 模块 | 业界需求 | 用例/证据 | 状态 |
| --- | --- | --- | --- |
| CSR | SpMV、残差、稀疏装配正确 | `algorithms_test` 精确 Poisson 解 | PASS |
| Jacobi/SOR | 对称正定系统收敛 | `algorithms_test` | PASS |
| CG | SPD 系统达到已知解析解 | `algorithms_test` 逐点误差 | PASS |
| BiCGStab | 非对称/对流扩散系统稳健收敛 | `algorithms_test`；`req_fvm` 对流矩阵 + breakdown 后 GMRES 回退 | PASS（带回退） |
| GMRES | 非对称系统收敛 | `algorithms_test`、`req_fvm` | PASS |
| ILU(0) | 预条件后接近直接解 | `algorithms_test` 与解析解比较 | PASS |
| 几何 MG | Poisson 解析解、网格缩放 | `multigrid_test` | PASS |
| 聚合 AMG | 大规模 Poisson 收敛 | `amg_test` | PASS（串行参考） |
| 分区 | 覆盖全部单元、负载均衡 | `req_mesh` 覆盖/负载 | PASS（串行） |
| Halo | 最近邻交换/全局归约 | `req_parallel` | PASS（串行参考；MPI 另列 BLOCKED） |
| MPI/PETSc/Hypre | 分布式并行 | 环境未安装 | BLOCKED |
| SoA CPU | 结构化数组内核 | `req_soa` | PASS |
| GPU 后端 | CUDA/OpenCL 加速 | 环境无 GPU 工具链 | BLOCKED |

## L2 几何/网格/区域/运动

| 模块 | 业界需求 | 用例/证据 | 状态 |
| --- | --- | --- | --- |
| 结构化网格 | 体积/中心/边界一致 | `req_mesh` 体积和中心 | PASS |
| 网格质量 | 长宽比/边长比/面积 | `req_mesh` 结构化+非结构 | PASS（参考） |
| 刚体/6DOF | 力/力矩积分、平移旋转 | `req_motion` | PASS（参考） |
| 浸没边界 | 罚力 + 体积力驱动 | `req_ibm` 投影体积力/罚力 | PASS（参考） |
| AMR | 标记、误差指示、延拓、限制、2:1 | `req_amr`、`req_motion` | PASS（参考） |
| Overset | 最近 donor、线性插值、hole cutting、组件移动/重叠合 | `req_mesh`、`req_chimera` | PASS（参考） |
| 非正交 | 任意面法向 + 非结构梯度 + 非结构 deferred correction | `req_nonorth`、`req_unstructured_gradient`、`req_unstructured_nonorth` | PARTIAL（线性场验证未通过） |
| CAD/边界层 | 二进制/ASCII STL 导入/导出、修复、边界层 | `req_cad` | PARTIAL（无 B-Rep/复杂几何） |
| 完整 Chimera | 背景+组件叠合、hole cutting | `req_chimera` | PARTIAL（无瞬态多体生命周期） |

## L3 数值内核

| 模块 | 业界需求 | 用例/证据 | 状态 |
| --- | --- | --- | --- |
| 稳态扩散 | 解析温度场 | `spec_diffusion` | PASS |
| 对流-扩散 | MMS 二阶收敛 | `spec_fvm_mms` 观测阶 ≥1.7 | PASS |
| 梯度 | 线性场精确 | `fvm_test` | PASS |
| 限制器 | 无过冲、无符号反转 | `req_fvm` | PASS |
| 对流格式 | 一致性与线性场精度 | `req_convection` | PASS（参考） |
| 边界条件 | Dirichlet/Neumann/Robin/Inlet/Outlet/Wall/Symmetry | `req_fvm` Robin 解析、进出口、Wall/Symmetry 零通量 | PASS（参考） |
| 瞬态 | Euler/BDF2/CN 保稳态/有界 | `transient_test` | PASS（参考） |
| 投影 | 无散、静止场不扰动 | `spec_flow` | PASS |
| PISO | 双压力修正后无散 | `flow_test` | PASS |
| SIMPLE | 顶盖驱动产生流动、连续、Ghia 基准 | `simple_test`；`simple_ghia` 为已知失败诊断（WILL_FAIL） | PARTIAL |
| 1D Euler | Sod 正性、质量/能量守恒 | `euler_test` | PASS |
| 2D 可压缩 | 2D HLLC/SSP-RK2、Sod 保持 | `spec_euler2d` | PASS（一阶参考） |
| 3D 可压缩 | 3D HLLC/SSP-RK2、Sod 保持 | `spec_euler3d` | PASS（一阶参考） |
| 密度基 2D | 2D 密度基 HLLC | `spec_euler2d` | PASS（一阶参考） |
| 密度基 3D | 3D 密度基 HLLC | `spec_euler3d` | PASS（一阶参考） |

## L4 物理模型

| 模块 | 业界需求 | 用例/证据 | 状态 |
| --- | --- | --- | --- |
| Spalart-Allmaras | 输运求解/正性 | `req_sa` | PASS（参考） |
| k-ε | 衰减/正性/源项 | `turbulence_test` | PASS（参考） |
| SST | 正性/衰减/混合函数 | `sst_test` | PASS（参考） |
| LES | Smagorinsky/WALE 标度 | `req_physics` 标度 | PASS（代数参考） |
| DES | 长度尺度切换 | `req_physics` 切换 | PASS（代数参考） |
| 壁面函数 | 对数律 | `req_physics` y+=100 | PASS（参考） |
| 转捩 | 间歇因子/起始 | `transition_test` | PASS（经验参考） |
| γ-Reθ | 双方程转捩/应变响应 | `req_transition` | PASS（简化参考） |
| 能量 | 导热解析、Robin | `energy_test` + `req_fvm` | PASS |
| P1 辐射 | 线性/黑体极限 | `req_physics` 线性 | PASS（灰体理想化） |
| DO/S2S | 非负、视角因子、灰体交换 | `req_radiation` | PASS（参考） |
| VOF | 有界、自由流保持、闭合域守恒、压缩 | `req_physics` 共享面通量守恒 | PASS（参考） |
| Euler-Euler | 曳力符号/混合密度 | `req_models` | PASS（参考） |
| 两相 0D | 滑移衰减 | `twofluid_test` | PASS（0D） |
| 颗粒 | 终端速度/蒸发/破碎 | `req_models` | PASS（参考） |
| 非牛顿/ Sutherland/多孔/旋转 | 本构趋势 | `req_physics` | PASS（代数） |
| 详细化学 | 多步 Arrhenius 机理 + 多维组分输运 | `req_chemistry`、`req_species` | PASS（参考） |
| 火焰面 | 插值/端点 | `req_physics` | PASS（表插值） |
| PSR/EDC | 反应率/耦合 | `reactor_test`、`reacting_test`、`req_models` | PASS（单步参考） |
| 多相求解器 | 相分数+两相速度+压力修正 | `req_multiphase` 静置/曳力/压缩压力投影；1D 参考 | PARTIAL（无 2D/3D） |

## L5 多物理耦合

| 模块 | 业界需求 | 用例/证据 | 状态 |
| --- | --- | --- | --- |
| nearest/RBF | 常数/线性保持 | `req_coupling` RBF 线性、CHT 解析 | PASS |
| Aitken | 有界松弛 | `req_coupling` | PASS |
| CHT | 串联热阻解析 | `req_coupling` | PASS |
| FSI | 弹簧-质量/附加质量/分区循环 | `req_coupling`、`req_partitioned` | PASS（参考） |
| 外部耦合 | 界面值收敛 | `external_test` | PASS（参考） |
| 分区 CHT/FSI | 界面迭代/弹簧-质量 | `req_partitioned` | PASS（参考） |

## L6/L7/L0/插件

| 模块 | 业界需求 | 用例/证据 | 状态 |
| --- | --- | --- | --- |
| 行业包 | 风洞/旋转/搅拌/燃烧流程 + 基准检查 | 元数据、Case/KPI/报告、run、benchmark-check | PARTIAL（基准是参考值，非完整实验数据） |
| Case Manager | 保存/加载/版本/重启 | Case 版本历史 + diffusion/energy/simple/projection/turbulence/reacting checkpoint | PASS（参考） |
| Solver Driver | 多模式序列 + depends_on 严格顺序 | `run-sequence` + Job 依赖 + runner gate | PASS（参考） |
| Parametric Engine | DOE/Nelder-Mead/扫描 | Go `NelderMead` + 扫描/DOE；未绑定 Job 目标函数 | PARTIAL |
| Monitor Bus | 探针/告警/早停 | SSE 快照 + `alert_below` 告警 + `watch` 自动取消 | PASS（参考） |
| DOE/LHS/Nelder-Mead | 采样/优化正确 | `coupling_test` | PASS |
| MMS/Richardson/GCI | 代码验证 | `infra_test` | PASS |
| Checkpoint | 二进制场往返 | `infra_test` | PASS |
| HDF5/ADIOS2 | 工业 I/O | 环境未安装 | BLOCKED |
| 单场 CSV I/O | 场快照读写/坏文件拒绝 | `req_io` | PASS |
| 完整并行 field I/O | 并行场输出 | 依赖 MPI | BLOCKED |
| 插件 ABI/加载 | 源项/模型可加载且源项改变解 | `plugin_loader`、`spec_plugin_effect` | PASS |
| 源项参与所有物理 | 通用源项 | 仅扩散核验证 | PARTIAL |
| 模型粘性逐单元 | 物理模型注入 | `SimpleOptions.viscosity_field` + `req_simple_viscosity` | PASS（参考） |
| 插件签名/打包 | 供应链安全 | `plugin/package.go` Ed25519 签名 + SHA-256 + `.cfpkg` 往返 | PASS（参考） |

## 本轮新增需求测试

- `engine/tests/req_fvm.cpp`：限制器、对称/Neumann、inlet/outlet、Robin 解析。
- `engine/tests/req_mesh.cpp`：体积/中心、质量、分区、AMR、Overset。
- `engine/tests/req_physics.cpp`：非牛顿/Sutherland/多孔/旋转、Arrhenius、火焰面、P1 线性、视角因子、VOF 自由流、两相滑移。
- `engine/tests/req_coupling.cpp`：RBF 线性保持、CHT 解析、Aitken、FSI。
- `engine/tests/spec_plugin_effect.cpp`：源项插件必须改变扩散解，而不只是加载成功。
- `engine/tests/spec_euler2d.cpp` / `spec_euler3d.cpp`：2D/3D Sod、行一致性、质量/能量守恒。
- `engine/tests/req_io.cpp`：单场 CSV 往返/坏 checkpoint 拒绝。
- `engine/tests/req_soa.cpp`：SoA CPU 内核。
- `engine/tests/req_chemistry.cpp`：多步 Arrhenius 机理/0D 批次反应。
- `engine/tests/req_partitioned.cpp`：分区 CHT 界面迭代/FSI 弹簧-质量。
- `engine/tests/req_cad.cpp`：二进制/ASCII STL 导入/导出、去退化/去重/顶点焊接、平板/折线边界层。
- `engine/tests/req_chimera.cpp`：背景+组件叠合、hole cutting 回退、组件移动/重叠合、多组件叠加。
- `engine/tests/req_multiphase.cpp`：1D 双流体静置/曳力/压缩压力投影。
- `engine/tests/req_motion.cpp`：6DOF 力/力矩积分、IBM 罚力、AMR 2:1 平衡。
- `engine/tests/req_sa.cpp`：Spalart-Allmaras 输运求解/正性。
- `engine/tests/req_models.cpp`：Euler-Euler 曳力/混合密度、颗粒终端速度/蒸发/破碎、PSR 反应。
- `engine/tests/req_radiation.cpp`：DO 非负、S2S 视角因子/灰体交换。
- `engine/tests/req_amr.cpp`：梯度误差指示器/标记。
- `engine/tests/req_convection.cpp`：Upwind/Central/QUICK/MUSCL 线性场面值。
- `engine/tests/req_transition.cpp`：γ-Reθ 应变响应。
- `engine/tests/spec_plugin_energy.cpp`：源项插件进入能量方程。
- `engine/tests/spec_plugin_reacting.cpp`：源项插件进入反应能量方程。
- `engine/tests/req_species.cpp`：多步机理耦合多维组分输运/质量分数归一。
- `engine/tests/req_simple_viscosity.cpp`：逐单元粘性改变 SIMPLE 动量解。
- `engine/tests/spec_restart.cpp`：diffusion checkpoint 写入/续算。
- `engine/tests/spec_restart_energy.cpp`：energy checkpoint 写入/续算。
- `engine/tests/spec_restart_simple.cpp`：SIMPLE u/v/p checkpoint 写入/续算。
- `engine_projection_restart_a/b`：projection checkpoint 写入/续算。
- `engine_turbulence_restart_a/b`、`engine_reacting_restart_a/b`：湍流/反应 checkpoint 续算。
- `spec_plugin_turbulence`：源项插件进入 k-ε 湍流方程。
- `POST /jobs/{id}/watch?stop_below=`：残差阈值早停。
- `POST /simulations/{id}/run-sequence`：projection/energy 步骤序列提交。
- `POST /industry-packages/{id}/benchmark-check`：KPI 对参考值/容差检查。
- `parametersweep.NelderMead`：二次目标优化测试。
- `engine/tests/req_parallel.cpp`：分区覆盖/负载、Halo、全局归约。
- `engine/tests/req_nonorth.cpp`：任意面法向非正交扩散通量。
- `engine/tests/req_unstructured_gradient.cpp`：非结构最小二乘梯度。
- `engine/tests/req_unstructured_nonorth.cpp`：非结构非正交常值场一致性。
- `engine/tests/req_ibm.cpp`：投影体积力驱动/罚力方向。
- `engine/tests/req_simple_ghia.cpp`：Ghia Re=100 基准诊断，当前为已知失败（CTest WILL_FAIL）。
- `GET /simulations/{id}/case-versions`：Case 版本历史。
- 这些用例发现并修复了：
  - 平行矩形视角因子公式错误（1×1、间距 1 时返回 0，正确约 0.1998）。
  - RBF 不能保持线性场（现加入线性多项式增广）。
  - Robin 边界缺少 `1+h d/(2k)` 修正（现通过解析解）。
- 已知未修复缺口见 `MODULE_GAPS.md`。
