<!--
同步影响报告
- 版本变更：1.0.0 → 2.0.0
- MAJOR 原因：
  - 项目治理对象从“独立点云评测工作台”重新定义为“服务 SimScope 的 FieldLab Core”。
  - 测试政策从所有可观察变化强制独立 Test-First，调整为关键风险必须自动化、Task 内完成测试与实现的风险驱动政策。
  - 删除通用运行生命周期、质量状态和可比较性作为核心治理要求；状态机改为仅由真实异步事件触发。
- 原则修订：
  - Evidence Before Claims → III. 风险驱动的测试与正确性证据
  - Stable Core and Directed Dependencies → I. 主产品一致性与职责边界 + II. 稳定核心与单向依赖
  - Test-First Delivery → III. 风险驱动的测试与正确性证据
  - Google-Based C++ Quality → IV. Google C++ 工程质量
  - Measured Performance and Resource Safety → V. 可测性能与资源安全
  - Reproducible Runs and Versioned Contracts → VI. 数值语义、可复现结果与版本化契约
  - Incremental Simplicity and Learning Evidence → VII. 增量交付、适时抽象与学习复盘
- 新增/强化内容：
  - FieldLab—SimScope 离线结果包与后期源码级集成规则
  - FieldLab v1 不维护正式状态机的门禁
  - 按算法复杂度区分性能底线
- 删除内容：
  - 通用运行状态历史、质量状态、可比较性状态和评测平台治理
  - 对 CMake 接线、文档和简单数据承载代码强制独立红灯提交
- 已同步文件：
  - ✅ .specify/templates/spec-template.md
  - ✅ .specify/templates/plan-template.md
  - ✅ .specify/templates/tasks-template.md
  - ✅ .specify/templates/checklist-template.md
  - ✅ specs/001-fieldlab-point-cloud-core/plan.md
  - ✅ specs/001-fieldlab-point-cloud-core/tasks.md
  - ✅ README.md
  - ✅ docs/README.md
- 命令模板：不存在 .specify/templates/commands 目录，无需更新。
- 延后事项：无。
-->

# FieldLab 项目宪章

> **文档定位**：FieldLab 项目的最高工程治理文件。
> **文档作用**：定义任何需求、架构、Task、代码和里程碑都不得绕过的质量、测试、性能和范围原则。
> **适用范围**：当前 FieldLab Core；未来 SimScope 使用 FieldLab 时，跨项目边界同样受本宪章约束。

## Core Principles

### I. 主产品一致性与职责边界

FieldLab 必须被建设为 SimScope 的纯 C++ 点云处理与验证核心，而不是独立算法评测平台。FieldLab 可以
独立构建、运行、测试和 Benchmark，但其产品价值必须能映射到点云处理、结果验证或 SimScope 数据消费。
Qt/OpenGL、相机、拾取、云图和公差交互属于 SimScope；算法、文件、结果包和正确性证据属于 FieldLab。
新增能力在进入规格前必须说明它属于哪一侧、服务哪条固定工作流，以及不实现会阻塞哪个里程碑。

理由：保持一个主产品链路能防止两个平行 Demo、范围膨胀和求职叙述分裂。

### II. 稳定核心与单向依赖

`fieldlab_core`、`fieldlab_algorithms`、`fieldlab_io` 和 `fieldlab_workflow` 必须独立于 Qt、OpenGL、CLI、
PCL 数据类型、平台进程 API 和 SimScope UI。依赖必须从 CLI/Result IO 指向 Workflow/Algorithms/IO，再指向
Core；第三方类型必须在明确边界转换。接口只能由真实编译边界、第二个实现或明确测试收益产生。禁止
服务定位器、无类型 ParameterMap、AnyData、任意算法图和动态插件预留。

理由：稳定、可测试的核心才能同时支持 CLI、离线结果包和未来 SimScope 进程内复用。

### III. 风险驱动的测试与正确性证据

算法、解析器、数值边界、资源边界、错误路径、结果契约和端到端工作流必须有自动化测试。每个核心算法
必须至少覆盖一个真值/正常案例、一个边界或退化案例和一个非法输入/失败案例。一个 Task 可以同时包含
测试、最小实现和验证，但在 Task 被标记完成前，测试必须存在、能够防止目标回归并通过。CMake 接线、
纯文档和简单数据转发不强制独立红灯提交，但必须提供与风险相称的验证。每个里程碑必须执行 quickstart
和 Sanitizer 门禁。

理由：测试是设计和正确性证据；治理必须严格覆盖高风险代码，同时避免制造低价值提交负担。

### IV. Google C++ 工程质量

生产 C++ 必须遵循项目对 Google C++ Style Guide 的明确适配。格式必须由 Google 派生 clang-format 执行；
代码必须通过配置的严格警告和 clang-tidy。头文件必须自包含，所有权和生命周期必须明确，优先使用 RAII
和值语义；原始拥有指针、未检查窄化、越界索引、非有限数值和全局可变状态必须被拒绝或在局部评审中
说明。公共 API 必须最小、const-correct，并记录数值、单位、坐标或所有权契约。

理由：代码风格只有与所有权、可移植性、数值安全和自动门禁结合时才具有工程价值。

### V. 可测性能与资源安全

任何“高性能”“可处理大数据”或优化结论必须来自 Release 构建、固定数据和可复现测量。报告必须记录
硬件、系统、编译器、构建模式、数据来源/生成参数、点数、算法参数、预热、重复次数、统计方法和内存
测量方式。优化前后必须使用同一正确性 oracle。外部计数、索引、字节数、路径和分配请求必须检查范围、
整数溢出和资源上限。不同复杂度算法必须分别设预算，禁止把暴力 ICP 与线性 I/O 共用虚假目标。

理由：性能是带上下文的工程事实；速度不能以丢失正确性或资源安全为代价。

### VI. 数值语义、可复现结果与版本化契约

坐标系、长度单位、矩阵布局、变换方向、角度单位、浮点容差、偏差定义和点索引关联必须在内存模型、
文件契约、测试和文档中保持一致。正式 FieldLab 结果必须记录输入摘要、实际参数、生产者版本、变换、
算法终止原因、指标和产物。FieldLab—SimScope 结果清单必须使用主/次版本，拒绝未知主版本并允许未知
次版本可选字段。只有必需产物全部写入和校验后才能发布 manifest；半成品不得伪装为成功结果。

理由：无法复现、无法解释坐标语义或无法安全消费的结果，不是可用的三维分析结果。

### VII. 增量交付、适时抽象与学习复盘

每个里程碑必须产生可构建、可测试、可演示的独立增量。必须先采用满足当前真实需求的最简单设计。
只有第二个真实实现完成后才提取类型明确的策略接口；只有 profiler/Benchmark 证明需要后才引入新的索引
或性能依赖；只有 SimScope 出现后台取消、并发、重试或 Worker 后才评审任务状态机。FieldLab v1 禁止
正式状态机、Dashboard、Worker/IPC、插件、数据库、SurfaceMesh 算法和点到网格偏差。每个里程碑复盘
必须包含代码、自动化证据、一个设计取舍、一个失败/限制和开发者自己的概念解释。

理由：适时抽象和范围止损能保护学习目标，并比堆叠未完成技术更能证明工程能力。

## Engineering Constraints and Quality Floors

- 基线为 C++20 和 target-based CMake；完整支持 64 位 Linux，FieldLab v1 必须完成 Windows x64 可重复构建验证。
- 默认构建不得依赖 Qt、OpenGL 或 PCL；PCL 只能以显式可选 feature 进入。
- Debug 开发必须启用严格警告和静态分析；每个里程碑必须通过 ASan/UBSan。出现共享内存并发后，工具链
  支持时必须增加 TSan。
- 任何变更不得在必需测试、格式、警告、静态分析或 Sanitizer 失败时通过里程碑审查。
- 50 万点“导入→摘要→单次刚体变换→写出”初始底线为参考机 Release 不超过 15 秒，峰值内存不超过
  原始双精度 XYZ 有效载荷的 4 倍。
- 10 万点体素或基础过滤初始底线为参考机 Release 不超过 5 秒。未达标必须记录 profiler 证据、原因和
  决策；不得通过修改数据或隐藏指标伪造通过。
- 暴力最近邻/ICP 只作为小型真值 oracle，不受上述线性流程预算约束；实际规模能力必须在 nanoflann/PCL
  决策后单独报告。
- 公开或生成数据必须记录来源、许可证或生成方式、真值定义和参数；公司保密数据不得进入仓库或演示。
- 代码覆盖率可以作为诊断，但不得替代真值、边界、失败、契约和端到端证据。

## Development and Review Workflow

1. **Specify**：明确文档定位、用户价值、FieldLab/SimScope 责任、包含/排除范围、可验收需求、边界和成功标准。
2. **Plan**：记录技术选型、备选方案、Target 依赖、所有权、数值、错误、结果契约、状态机结论、测试和性能策略。
3. **Tasks**：按用户故事和里程碑生成带精确路径的 Task；每项控制为一个主要概念和可审查增量。
4. **Implement**：在 Task 内先建立关键风险测试或 oracle，再完成最小实现、运行全量相关门禁并重构。
5. **Review**：开发者提交 Task ID、diff/commit、命令输出、自己的技术解释、一个取舍和一个不确定点。
6. **Integrate**：文档、示例、结果契约和行为保持一致；无临时调试输出、禁用测试、未归属 TODO 或未知警告。
7. **Milestone Gate**：quickstart、Sanitizer、审查记录和范围复核通过后，才进入下一产品增量。

导师/架构审查必须检查：需求符合性、Google C++、所有权、数值语义、错误处理、测试价值、性能证据、
契约兼容、依赖方向和范围控制。开发者必须能解释合入代码，不能只以“工具生成”作为理由。

## Governance

本宪章在与路线图、临时习惯或旧规格冲突时拥有最高优先级。正式需求、计划、Task、里程碑审查和代码
变更必须进行与范围匹配的 Constitution 检查。

修订必须包含：书面理由、受影响原则和文档、迁移影响、同步后的模板以及项目所有者批准。版本遵循语义
版本：原则删除/重定义或不兼容治理变更提升 MAJOR；新增原则或实质性强制要求提升 MINOR；无语义澄清
提升 PATCH。Ratified 保留首次采纳日期，Last Amended 记录本次批准日期。

复杂度例外必须说明：违反的原则、真实需求、已考虑的简单替代、退出/回滚条件和批准记录。重复例外必须
触发规格、架构或宪章复审，不能长期静默绕过。

项目所有者拥有最终治理决定权。Codex 作为导师和架构/代码审查者提供证据与建议，但开发者对理解、
解释和维护所有合入变更负责。

**Version**: 2.0.0 | **Ratified**: 2026-07-12 | **Last Amended**: 2026-07-12
