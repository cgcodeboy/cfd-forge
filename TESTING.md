# 测试说明

本项目测试分为两层：

- **Go 单元/模块测试**：API、应用服务、domain、SQLite 仓储、引擎 runner、配置、中间件、web。
- **C++ 模块测试**：算法库、数值求解器、物理模型、插件 ABI/加载器、引擎 CLI 模式。

所有测试都不需要安装 MPI/PETSc/HDF5/ADIOS2。

## 一键命令

```bash
# Go
go test ./...
go vet ./...
go test -race ./...

# C++
cmake -S engine -B build/engine -DCMAKE_BUILD_TYPE=Release
cmake --build build/engine -j
ctest --test-dir build/engine --output-on-failure
```

本机当前使用 `/tmp/cfd-engine-build` 作为 CMake 构建目录。

## Go 测试覆盖

当前有测试的包：

| 包 | 内容 |
| --- | --- |
| `api` | 健康检查、simulation/job/plugin/sweep/industry 路由、SSE、错误映射 |
| `api/dto` | domain → API DTO 映射 |
| `api/handlers` | handler 直连测试、请求解码、industry handler |
| `api/middleware` | request id、tenant、CORS、recover、logging/flush |
| `api/response` | JSON envelope、错误码映射 |
| `cmd/cfdforge` | 数据库打开与 driver 选择 |
| `internal/application/*` | simulation、job、plugin、parameter sweep 用例 |
| `internal/domain/*` | job、simulation、plugin、sweep、tenant、identity、industry |
| `internal/infrastructure/config` | 默认值、环境变量、非法配置 |
| `internal/infrastructure/database` | SQLite 迁移、仓储 CRUD、事务回滚、seed |
| `internal/infrastructure/database/sqlite` | 文件创建、foreign_keys、内存库 |
| `internal/infrastructure/database/mysql` | 非法 DSN 失败路径（无 MySQL 服务） |
| `internal/infrastructure/engine` | 模拟 runner、真实进程 runner、失败路径 |
| `web` | 嵌入式工作台静态文件 |

## CTest 测试

当前 CTest 共 86 个测试，主要覆盖：

- 线性求解器：Jacobi/SOR/CG/BiCGStab/GMRES/ILU0/MG/AMG
- FVM：梯度、限制器、对流、扩散、瞬态、非正交 x/y 修正
- 非结构网格：节点/单元、面拓扑、扩散/上风对流/统一标量装配
- 投影/PISO/SIMPLE
- 1D Euler Sod
- k-ε/SST/转捩/转捩输运
- P1/DO/S2S/辐射-能量
- VOF/Euler-Euler/颗粒/两相
- PSR/EDC 反应
- 耦合/外部耦合/DOE/V&V/checkpoint
- 6DOF/AMR/Overset/区域/多块/边界层/加密/质量修复
- 行业 KPI
- 源项/模型插件动态加载
- 引擎 CLI 模式：diffusion/simple/projection/k-epsilon/sst/euler/energy/reacting
- 引擎输出 field.csv / summary.json 结构检查
- 规格测试：解析解扩散、Euler 质量/能量守恒、静止投影、SIMPLE 顶盖驱动、FVM MMS 二阶收敛
- 需求测试：限制器、边界条件、网格/AMR/Overset/Chimera（含组件移动）、视角因子、RBF 线性保持、CHT/FSI、源项插件实际效果、1D 双流体压力耦合、VOF 闭合域守恒、行业包运行工作流、Case 版本历史、Monitor watch 早停、求解模式序列 + Job 依赖顺序、Nelder-Mead 优化、行业基准检查
- 已知失败诊断：`simple_ghia`（CTest WILL_FAIL），用于显式记录 SIMPLE 未达 Ghia 基准

## 规格驱动测试与实现驱动测试的区别

- `internal/...` 和 `api/...` 下的单元测试主要是白盒回归测试。
- `tests/contract` 是黑盒 API 契约测试：租户隔离、状态码、Case 控制、设计点数量、重启语义。
- `engine/tests/spec_*.cpp` 使用解析解、守恒律和不变量，不读取实现内部结构。

## 不覆盖或只能做失败路径的部分

- MySQL 真连接：本机没有 MySQL 服务，仅测试非法 DSN 和仓储接口复用。
- MPI/PETSc/Hypre/HDF5/ADIOS2：环境未安装，对应 ⛔ 项不做运行测试。
- `cmd/cfdforge` 的完整 `run()`：需要长期运行 HTTP server 和信号，只测试可分离的 `openDatabase`。
- CAD/几何内核、混合网格生成、完整工业行业流程：仍是矩阵中的未完成项，没有假装成已测。
