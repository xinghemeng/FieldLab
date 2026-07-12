# 实施计划：FieldLab Core 点云处理与验证核心

> **文档定位**：Spec-Kit 系统设计与实施规划文档（Speckit Plan 产物）。
> **文档作用**：在正式需求基础上确定技术选型、模块边界、依赖方向、数据流、结果契约、测试策略、
> 性能策略和扩展条件；它指导任务拆分，但不包含业务代码。
> **主要读者**：项目开发者、架构/代码审查者、未来 SimScope 开发者。
> **非目标**：不设计 SimScope UI，不实现通用算法平台，不提前设计 Worker、插件或复杂状态机。

**特性目录**：`001-fieldlab-point-cloud-core`
**日期**：2026-07-12
**需求规格**：[spec.md](spec.md)
**产品定位**：[product-positioning.md](product-positioning.md)
**功能说明**：[functional-specification.md](functional-specification.md)

## 摘要

FieldLab Core 将建设为一组可独立构建、测试和复用的纯 C++ 点云处理库，以及用于开发验证的固定工作流
CLI。首个 MVP 完成点云生成/导入、空间摘要、已知刚体变换、对应点误差和点云写出；随后尽早稳定
FieldLab—SimScope 结果包，再加入体素降采样、基础过滤、点到点配准、最近邻偏差和可复现 Benchmark。

系统采用“库优先、固定工作流、CLI 适配、结果包集成”的轻量架构。FieldLab 与 SimScope 支持两种关系：

1. **离线集成**：FieldLab CLI 生成版本化结果包，SimScope 读取并展示。
2. **进程内集成**：SimScope 后续在后台任务中直接链接 Core/Algorithms/Workflow CMake Target。

FieldLab v1 不引入正式状态机。同步固定流程使用普通控制流、`ProcessingStage` 诊断阶段和结构化错误；
配准单独维护收敛结果。只有 SimScope 真正出现后台执行、取消、并发任务或 Worker 时，才在其应用层
设计任务状态机。

## 技术上下文

**语言与标准**：C++20；CMake 最低版本 3.25；以 Ninja 为推荐生成器。

**主要依赖**：

- Eigen 3.4.x：矩阵、刚体变换、SVD 和配准数学。
- CLI11 2.x：固定命令、类型明确参数、帮助和退出码适配。
- nlohmann/json 3.11.x：处理配置和结果清单 JSON 读写。
- GoogleTest/GoogleMock 1.14+：单元、组件、契约和端到端测试。
- Google Benchmark 1.8+：算法微基准与规模趋势记录；不替代端到端性能场景。
- nanoflann 1.6+：仅在 M4、由实测证明暴力最近邻不足后用于 KD-Tree 查询。
- PCL 1.14+：M5 可选配准对照，不进入默认构建、核心模型或结果契约。

**依赖获取**：以 vcpkg manifest 模式作为可重复依赖基线；系统包方式可作为高级用户路径，但不得改变
Target 边界和测试结果。

**存储与交换**：本地文件；输入/几何产物使用 XYZ 和限定范围的 ASCII PLY；处理配置和结果清单使用
JSON；偏差场首期使用带 `point_index` 的 CSV。无数据库。

**测试工具**：CTest + GoogleTest；clang-format；clang-tidy；严格编译警告；ASan/UBSan；引入共享内存
并发后再启用 TSan。

**目标平台**：64 位 Linux 为完整支持平台；Windows x64 为 v1 构建验证平台。

**项目类型**：单仓库、多 CMake Target 的 C++ 库、CLI、测试与 Benchmark 项目。

**性能目标**：

- 50 万点的导入、空间摘要、单次刚体变换和写出在参考机 Release 构建下不超过 15 秒。
- 10 万点体素降采样或基础过滤在参考机 Release 构建下不超过 5 秒。
- 50 万点基础链路峰值内存不超过原始双精度 XYZ 有效载荷的 4 倍。
- 自写暴力最近邻和简化 ICP 只承诺小型真值数据；真实规模目标在 nanoflann/PCL 集成后另行记录。

**关键约束**：

- `core`、`algorithms`、`io`、`workflow` 不依赖 Qt、OpenGL 或 PCL 数据类型。
- 领域模型不接受无类型参数表，不提供任意算法图、服务定位器或动态注册中心。
- 结果文件是稳定跨项目契约；当前不承诺稳定 C++ ABI。
- 点坐标使用连续所有权和值语义；优化前必须先测量。
- SimScope 暂不实现，但 M2 后即可基于结果包开始点云显示垂直切片。

**规模与范围**：单人学习项目；核心数据规模从人工小数据到 50 万点；自写 ICP 真值数据建议不超过
数万点，具体边界由 M4 Benchmark 决定。

## Constitution 检查

*门禁：研究前检查，设计后复查；最终 Constitution 修订后再次复查。*

最终 Constitution v2.0.0 已按新定位完成修订：删除通用运行生命周期/质量状态治理，采用风险驱动测试，
并明确 FieldLab 服务 SimScope、当前不维护正式状态机。以下设计已重新复查，无原则冲突。

| 治理门禁 | 本设计响应 | 结果 |
|---|---|---|
| 正确性结论必须有证据 | 变换、预处理、配准和偏差均规划真值、边界和失败案例 | 通过 |
| 核心依赖必须向内 | Target 依赖由 CLI/Result IO → Workflow/Algorithms/IO → Core 单向收敛 | 通过 |
| 关键风险必须自动测试 | 算法、解析器、数值边界、错误和结果契约强制测试 | 通过 |
| Google C++ 质量门禁 | Google 派生格式、严格警告、clang-tidy、RAII、Sanitizer | 通过 |
| 性能结论必须可复现 | 分算法规模目标、参考机信息、重复统计和 profiler 证据 | 通过 |
| 结果必须可复现和兼容 | 固定参数结构、结果清单版本、坐标/单位/关联规则 | 通过 |
| 简洁优先 | 删除 AlgorithmCase、注册中心、比较服务、全局状态机和 Worker 预留 | 通过 |
| 服务 SimScope 而不耦合 UI | 同时支持结果包离线集成和源码级库集成 | 通过 |

### 设计后复查

- 模块数量来自真实编译和复用边界，没有为每个类建立接口。
- `fieldlab_workflow` 只编排一条固定流程，不解释任意步骤图。
- `ProcessingStage` 只用于诊断/进度，不持久化状态历史，也不构成状态机。
- `fieldlab_result_io` 的独立 Target 由 SimScope 离线读取需求支撑。
- nanoflann 与 PCL 均在真实规模或第二实现出现后才引入。

## 总体架构

### 1. 编译期组件与依赖方向

```mermaid
flowchart BT
    Core[fieldlab_core]
    Algorithms[fieldlab_algorithms]
    IO[fieldlab_io]
    Workflow[fieldlab_workflow]
    ResultIO[fieldlab_result_io]
    CLI[fieldlab_cli]
    PCL[fieldlab_pcl 可选]
    SimScope[未来 SimScope]

    Algorithms --> Core
    IO --> Core
    Workflow --> Algorithms
    Workflow --> Core
    ResultIO --> Workflow
    ResultIO --> IO
    ResultIO --> Core
    CLI --> IO
    CLI --> Workflow
    CLI --> ResultIO
    PCL --> Core
    PCL --> Workflow
    SimScope --> Core
    SimScope --> Workflow
    SimScope --> ResultIO
```

### 2. 组件职责

| Target | 负责 | 明确不负责 |
|---|---|---|
| `fieldlab_core` | Point3d、PointCloud、Aabb3d、RigidTransform、DeviationField、指标、错误、单位/坐标系 | 文件、JSON、CLI、算法编排、Qt/OpenGL |
| `fieldlab_algorithms` | 变换、对应点误差、体素、过滤、最近邻、刚体求解、ICP、最近邻偏差 | 路径、文件格式、结果目录、终端输出 |
| `fieldlab_io` | XYZ/ASCII PLY 和固定配置 JSON 的读取写出 | 算法选择、UI、通用 Importer 插件 |
| `fieldlab_workflow` | 类型明确的 AnalysisRequest/Result 和固定“预处理→配准→偏差”内存流程 | 文件路径、任意步骤图、任务调度 |
| `fieldlab_result_io` | 结果包 v1 读写、版本/关联/完整性校验 | 算法实现、UI 显示、运行历史平台 |
| `fieldlab_cli` | 参数解析、文件加载、调用库、错误/退出码、结果导出 | 数学实现、直接操作 Qt/OpenGL |
| `fieldlab_pcl` | 可选 PCL 数据转换与一个配准对照 | 默认数据模型、默认构建、结果契约 |

### 3. 固定处理数据流

```mermaid
sequenceDiagram
    participant U as 开发者/脚本
    participant C as fieldlab_cli
    participant I as fieldlab_io
    participant W as fieldlab_workflow
    participant A as fieldlab_algorithms
    participant R as fieldlab_result_io

    U->>C: analyze --measured --reference --config --output
    C->>I: 读取点云和强类型配置
    I-->>C: PointCloud + AnalysisOptions
    C->>W: Analyze(AnalysisRequest)
    W->>A: 可选体素/过滤
    W->>A: 配准和最近邻偏差
    A-->>W: AnalysisResult
    W-->>C: 领域结果、终止原因和阶段耗时
    C->>R: 写入临时结果目录
    R->>R: 校验产物和关联，最后发布 manifest.json
    R-->>C: ResultPackageSummary
    C-->>U: 成功摘要或结构化错误
```

### 4. SimScope 集成

#### 阶段 A：离线结果包

M2 后，SimScope 可只链接 `fieldlab_result_io`/`fieldlab_core`，或实现独立契约读取器，加载：

- 处理后的 measured 点云；
- reference 点云；
- measured→reference 变换；
- 与 measured 点顺序一一对应的偏差；
- 配准和处理指标。

SimScope 使用同一 measured 顶点缓冲和变换矩阵切换配准前后，不需要 FieldLab 重复导出 aligned 点云。

#### 阶段 B：进程内调用

SimScope 需要交互式运行算法时，在 Qt 应用层后台线程调用 `fieldlab_workflow`。线程、进度、取消和 UI
任务生命周期由 SimScope Controller 管理；FieldLab 库只提供可重入、无全局可变状态的算法接口。

当前不承诺二进制 ABI；两个项目在同一源码工作区或通过源码级包/CMake Target 集成。

## 关键设计决策

### 1. 状态机

**结论：FieldLab v1 不引入、不维护正式状态机，也不使用状态机框架。**

原因：当前 CLI 是同步、线性、无暂停/重试/并发分支的固定流程。维护状态迁移只会增加非法组合、测试和
持久化负担。当前只定义：

```text
ProcessingStage = Loading / Preprocessing / Registration / Deviation / Exporting
OperationResult = Success / Failure
RegistrationTerminationReason = Converged / MaxIterations / InsufficientCorrespondences /
                                Degenerate / NumericalFailure
```

触发重新评估的条件：SimScope 后台执行出现取消、并发任务、重试/恢复或 Worker。届时状态机属于 SimScope
应用任务层，可先用 enum + 集中迁移函数；仍不默认采用 Boost.SML 等框架。

### 2. 数据表示与所有权

- `Point3d` 使用 `double`，`PointCloud` 以 `std::vector<Point3d>` AoS 连续拥有位置。
- 法线等可选属性必须为空或与位置等长；v1 算法不依赖法线。
- Core 公开模型不暴露 PCL 类型；Eigen 用于算法内部数学和小型矩阵值。
- 算法输入使用 `const PointCloud&`/只读视图，结果通过值返回和移动转移所有权。
- SimScope 转 GPU 前自行选择 float32，FieldLab 不持有 OpenGL 资源。

### 3. 错误处理

- 预期错误使用项目最小 `Result<T>` + `ErrorInfo`，包含 code、stage、message、context。
- 不构建通用 monadic 库；只支持检查、取值和错误传播所需能力。
- 文件和参数错误在进入算法前返回；配准未收敛通过 `RegistrationResult` 的终止原因表达。
- 未预期异常在 CLI 边界转为内部错误，禁止向用户泄漏未处理异常。

### 4. 结果包完整性

- 先在临时目录写出全部产物并重新校验。
- `manifest.json` 最后写入，再通过同文件系统原子重命名发布结果目录。
- v1 不强制内容加密哈希；记录相对路径、字节数、点数和结构校验。若回归/分发场景证明需要，再增加
  SHA-256 可选字段，不在 MVP 自研哈希实现。
- 结果清单只描述成功结果；失败通过 CLI 结构化错误和测试日志表达，不持久化通用运行历史。

### 5. 点云与偏差关联

- 结果包的 `measured.ply` 是预处理后的 measured 点云，仍位于 measured 坐标系。
- `measured_to_reference` 在显示或计算时将其映射到 reference 坐标系。
- `deviation.csv` 的 `point_index` 对应 `measured.ply` 的点顺序；偏差在应用变换后的 reference 坐标系计算。
- v1 偏差为无符号最近邻欧氏距离；有符号/点到网格偏差另立规格。

### 6. 抽象时机

- 首个算法直接用类型明确的函数/类。
- 暴力最近邻与 KD-Tree 都真实存在后，才提取 `NearestNeighborSearch` 策略边界。
- 自写 ICP 与 PCL ICP 都真实接入且调用方需要替换后，才提取 `RegistrationStrategy`。
- 绝不创建通用 `IAlgorithm`、`ParameterMap`、`AnyData` 或插件注册表。

## 项目结构

### 本特性文档

```text
specs/001-fieldlab-point-cloud-core/
├─ spec.md                         # 正式需求规格
├─ product-positioning.md          # 产品定位与功能评审
├─ functional-specification.md     # 详细功能行为
├─ plan.md                         # 本系统设计
├─ research.md                     # 技术决策依据
├─ data-model.md                   # 领域数据与关联语义
├─ quickstart.md                   # 端到端验收指南
├─ contracts/
│  ├─ cli-contract.md
│  ├─ analysis-config.schema.json
│  ├─ result-manifest.schema.json
│  └─ simscope-integration-contract.md
├─ checklists/requirements.md
└─ tasks.md                        # Speckit Tasks 产物
```

### 计划源码结构

```text
CMakeLists.txt
CMakePresets.json
cmake/
├─ CompilerWarnings.cmake
├─ Sanitizers.cmake
├─ StaticAnalysis.cmake
└─ Dependencies.cmake
include/fieldlab/
├─ core/
├─ algorithms/
├─ io/
├─ workflow/
└─ result_io/
src/
├─ core/
├─ algorithms/
│  ├─ transform/
│  ├─ preprocessing/
│  ├─ registration/
│  └─ deviation/
├─ io/
│  ├─ point_cloud/
│  └─ config/
├─ workflow/
├─ result_io/
├─ cli/
└─ integrations/pcl/
tests/
├─ core/
├─ algorithms/
├─ io/
├─ workflow/
├─ result_io/
├─ cli/
├─ fixtures/
└─ support/
benchmarks/
├─ algorithms/
├─ workflow/
└─ datasets/
examples/
├─ data/
├─ configs/
└─ expected-results/
docs/
├─ architecture/
├─ development/
├─ formats/
├─ performance/
└─ reviews/
```

**结构决策**：物理目录与 CMake Target 对齐。`fieldlab_result_io` 被保留为独立边界，因为 SimScope 需要
读取结果包而不链接 CLI；`fieldlab_workflow` 只处理内存对象，使 CLI 和未来 SimScope 能复用同一流程。

## 构建与依赖策略

- 使用 target-based CMake，禁止全局 include/link/definition 污染。
- `fieldlab_core` 不链接第三方库；Eigen 只从 algorithms 的公共/私有接口按实际需要传播。
- vcpkg manifest 固定版本；PCL 通过 feature/选项显式启用。
- 预设至少包含 `dev`、`asan-ubsan`、`release` 和 `windows-msvc` 文档化配置。
- 第三方头文件使用 SYSTEM include 或独立 Target，不能通过降低全局警告掩盖项目问题。

## 验证策略

| 层次 | 必须证据 |
|---|---|
| Core | 值对象不变量、空数据、有限数、单位/坐标系和所有权测试 |
| Algorithms | 真值、边界、退化、非法参数和数值容差测试 |
| I/O | 合法/损坏 fixture、点数/大小溢出、round-trip 测试 |
| Workflow | 固定步骤启停、失败短路、终止原因和结果关联测试 |
| Result IO | Schema、路径安全、点云—偏差关联、版本兼容和最后发布测试 |
| CLI | 帮助、退出码、stdout/stderr 和 quickstart 端到端测试 |
| Performance | Release、参考机、固定生成器、重复统计和 profiler 记录 |

测试采用风险驱动原则：算法、解析器、数值、错误和契约必须自动测试；简单 CMake 接线、纯数据转发和
文档不强制单独红灯提交，但每个 Task 完成前必须有与风险匹配的验证证据。

## 实施里程碑

| 里程碑 | 主要交付 | 进入下一阶段门禁 |
|---|---|---|
| M0 工程基线 | CMake Targets、CLI 空壳、Tests、Benchmark、质量工具 | 无 IDE 私有工程即可构建测试 |
| M1 / MVP | PointCloud/AABB、生成/导入、已知变换、对应点误差、PLY 写出 | 通用查看器可看到输入/输出差异，真值测试通过 |
| M2 契约切片 | 结果包 v1、独立读取器/契约测试、SimScope 示例 | 消费者不链接 algorithms 即可正确读取 |
| M3 预处理 | 体素、基础过滤、点数/范围/耗时与性能基线 | 真值/边界通过，输出可视且结果包可读取 |
| M4 配准偏差 | 最近邻、SVD 求解、ICP、偏差、analyze 固定流程 | 真值恢复、失败诊断、偏差关联全部通过 |
| M5 v1 收敛 | 可选 nanoflann/PCL、50 万点基线、Windows、文档与演示 | Constitution、quickstart 和最终验收矩阵通过 |

## 复杂度跟踪

当前无 Constitution 豁免。以下复杂度明确禁止提前引入：通用流水线引擎、算法注册中心、动态插件、
运行状态历史、Worker/IPC、数据库和 UI 框架。
