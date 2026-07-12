# 可执行任务：FieldLab Core 点云处理与验证核心

> **文档定位**：Spec-Kit 可执行任务清单（Speckit Tasks 产物）。
> **文档作用**：这是开发者从工程骨架到 FieldLab v1 的唯一实施顺序，也是导师逐 Task 进行代码质量、
> 架构、测试和性能审查的依据。
> **任务粒度**：每项通常为 2—6 小时、一个主要概念；同一行为的测试、最小实现和验证放在同一个 Task。
> **非目标**：本清单不实现 SimScope UI，不授权通用评测平台、Worker/IPC、插件或状态机。

**输入文档**：`spec.md`、`product-positioning.md`、`functional-specification.md`、`plan.md`、`research.md`、
`data-model.md`、`contracts/`、`.specify/memory/constitution.md`

## 清单格式

```text
任务格式：复选框 + Txxx + 可选并行标记 + 可选用户故事标记 + 动作/路径/完成条件
```

- `[P]`：与当前阶段其他标记任务修改不同文件，且没有未完成的数据依赖。
- `[USn]`：映射 `spec.md` 用户故事。
- 每个 Task 完成后提交 diff/commit、测试命令与输出、关键设计解释、一个取舍和一个仍不确定点给导师审查。

## Phase 1：M0 工程基线

**目的**：建立不依赖 IDE 的 C++20 多 Target 工程和质量工具，不实现点云业务。

- [ ] T001 在 `CMakeLists.txt`、`src/CMakeLists.txt`、`tests/CMakeLists.txt`、`benchmarks/CMakeLists.txt` 建立 `fieldlab_core`、`fieldlab_algorithms`、`fieldlab_io`、`fieldlab_workflow`、`fieldlab_result_io`、`fieldlab_cli`、tests 和 benchmarks 空目标；完成条件为 configure/build/ctest 成功
- [ ] T002 [P] 在 `CMakePresets.json` 定义 `dev`、`asan-ubsan`、`release` 及对应 build/test presets，并在 `README.md` 记录命令
- [ ] T003 [P] 在 `vcpkg.json` 和 `cmake/Dependencies.cmake` 固定 Eigen、CLI11、nlohmann-json、GoogleTest、Google Benchmark 依赖，PCL/nanoflann 不进入默认依赖
- [ ] T004 [P] 在 `cmake/CompilerWarnings.cmake`、`cmake/Sanitizers.cmake`、`cmake/StaticAnalysis.cmake` 配置严格警告、ASan/UBSan 和 clang-tidy，并验证一个临时违规能够被发现后移除
- [ ] T005 [P] 在 `.clang-format`、`.clang-tidy`、`docs/development/cpp-style.md` 固化 Google C++ 适配、所有权、头文件、转换、数值和错误规则
- [ ] T006 在 `src/cli/main.cpp` 和 `tests/cli/version_help_test.cpp` 实现最小 `--help`/`--version`，测试 stdout/stderr 和退出码
- [ ] T007 在 `docs/reviews/m0-engineering-baseline.md` 记录构建、测试、格式、静态分析、Sanitizer 结果和 Target 依赖图，完成 M0 导师审查

**阶段门禁**：干净构建目录可配置、构建和测试；默认构建不包含 Qt、OpenGL、PCL 或业务算法。

---

## Phase 2：共享领域基础

**目的**：建立所有用户故事共用的值对象、错误语义和测试工具；不引入运行状态机。

- [ ] T008 [P] 在 `include/fieldlab/core/error.h`、`include/fieldlab/core/result.h`、`src/core/error.cpp`、`tests/core/error_result_test.cpp` 实现最小 `ErrorInfo`/`Result<T>` 和 `ProcessingStage`，覆盖 code、stage、context 与移动语义
- [ ] T009 [P] 在 `include/fieldlab/core/point3d.h`、`include/fieldlab/core/coordinate_metadata.h`、`src/core/point3d.cpp`、`tests/core/point3d_test.cpp` 实现有限坐标、长度单位和坐标系校验
- [ ] T010 [P] 在 `include/fieldlab/core/aabb3d.h`、`src/core/aabb3d.cpp`、`tests/core/aabb3d_test.cpp` 实现有效/无效 AABB、扩展、中心与 extent 真值测试
- [ ] T011 在 `include/fieldlab/core/point_cloud.h`、`src/core/point_cloud.cpp`、`tests/core/point_cloud_test.cpp` 实现连续 positions、可选 normals 不变量、geometry_id、点数、包围盒和质心
- [ ] T012 在 `include/fieldlab/core/rigid_transform.h`、`src/core/rigid_transform.cpp`、`tests/core/rigid_transform_test.cpp` 实现 source→target 刚体变换、合法性、组合和求逆；覆盖恒等、平移、旋转和 frame 不匹配
- [ ] T013 [P] 在 `tests/support/approx_matchers.h`、`tests/support/temp_directory.h`、`tests/fixtures/README.md` 建立浮点断言、临时目录和 fixture 来源/真值/许可证规则
- [ ] T014 在 `tests/architecture/target_dependency_test.cmake` 和 `docs/architecture/dependency-rules.md` 检查/说明 Core 不依赖 IO/CLI/Qt/OpenGL/PCL，并完成共享领域基础审查

**阶段门禁**：领域值对象测试通过，所有权和数值约定可以由开发者独立解释；没有 RunState/状态迁移框架。

---

## Phase 3：用户故事 1——点云数据与刚体变换 MVP（P1）🎯

**目标**：生成或读取点云、输出摘要、应用已知刚体变换并写出可视点云，同时用对应点真值证明结果。

**独立验收**：执行 `quickstart.md` M1 场景；通用查看器能打开输入和输出，坐标/AABB/误差测试通过。

- [ ] T015 [P] [US1] 在 `include/fieldlab/algorithms/synthetic_point_cloud.h`、`src/algorithms/transform/synthetic_point_cloud.cpp`、`tests/algorithms/synthetic_point_cloud_test.cpp` 实现确定性 cube/grid 生成器和 seed/参数真值测试
- [ ] T016 [US1] 在 `src/cli/generate_command.cpp`、`tests/cli/generate_command_test.cpp` 实现 `generate` 命令、描述 JSON 和非法 count/路径测试
- [ ] T017 [P] [US1] 在 `include/fieldlab/io/xyz_io.h`、`src/io/point_cloud/xyz_reader.cpp`、`src/io/point_cloud/xyz_writer.cpp`、`tests/io/xyz_io_test.cpp` 实现 XYZ 注释/空白/非有限值/列数错误和 round-trip
- [ ] T018 [P] [US1] 在 `include/fieldlab/io/ply_io.h`、`src/io/point_cloud/ascii_ply_reader.cpp`、`tests/io/ascii_ply_reader_test.cpp` 实现限定 ASCII PLY vertex 读取，拒绝二进制、点数不符和截断文件
- [ ] T019 [US1] 在 `src/io/point_cloud/ascii_ply_writer.cpp`、`tests/io/ascii_ply_writer_test.cpp` 实现确定性 PLY 写出和重新读取等价测试
- [ ] T020 [US1] 在 `src/cli/inspect_command.cpp`、`tests/cli/inspect_command_test.cpp` 实现 `inspect` 的 human/JSON 摘要、stdout/stderr 和输入错误退出码
- [ ] T021 [P] [US1] 在 `include/fieldlab/algorithms/apply_transform.h`、`src/algorithms/transform/apply_transform.cpp`、`tests/algorithms/apply_transform_test.cpp` 实现非原地刚体变换和 frame/单位校验
- [ ] T022 [P] [US1] 在 `include/fieldlab/io/transform_json.h`、`src/io/config/transform_json.cpp`、`tests/io/transform_json_test.cpp` 实现 4×4 行数组读写、正交性和方向校验
- [ ] T023 [US1] 在 `src/cli/transform_command.cpp`、`tests/cli/transform_command_test.cpp` 实现 `transform` 命令、禁止覆盖输入和输出摘要
- [ ] T024 [P] [US1] 在 `include/fieldlab/algorithms/corresponding_point_error.h`、`src/algorithms/deviation/corresponding_point_error.cpp`、`tests/algorithms/corresponding_point_error_test.cpp` 实现对应点距离、Min/Max/Mean/StdDev/RMSE 和数量不匹配错误
- [ ] T025 [US1] 在 `examples/data/cube.xyz`、`examples/configs/known-transform.json`、`tests/fixtures/point-cloud/truncated.ply`、`tests/cli/m1_workflow_test.cpp` 建立 MVP 成功/失败端到端场景
- [ ] T026 [US1] 在 `docs/reviews/m1-mvp-data-loop.md` 记录 API、所有权、矩阵约定、测试、Sanitizer、通用查看器截图位置和已知限制，完成 M1 导师审查

**阶段门禁**：MVP 可独立演示；未完成 M1 审查前不得实现体素、ICP、PCL 或 SimScope UI。

---

## Phase 4：用户故事 2——SimScope 结果包契约（P2）

**目标**：尽早稳定不依赖算法平台的结果包，使 SimScope 可以开始点云与偏差显示垂直切片。

**独立验收**：独立消费者测试只链接 Core/Result IO，不链接 Algorithms，也能读取随附结果包并拒绝损坏包。

- [ ] T027 [P] [US2] 在 `include/fieldlab/core/deviation_field.h`、`include/fieldlab/core/analysis_metrics.h`、`src/core/deviation_field.cpp`、`tests/core/deviation_field_test.cpp` 实现 geometry_id 关联、长度/单位不变量和统计值
- [ ] T028 [US2] 在 `include/fieldlab/workflow/analysis_result.h`、`src/workflow/analysis_result.cpp`、`tests/workflow/analysis_result_test.cpp` 实现包含 alignment_method 和 measured_to_reference、且不保存 aligned 点云的最小 AnalysisResult，并验证 measured+transform+deviation 关联；RegistrationResult 在 M4 再扩展
- [ ] T029 [US2] 在 `include/fieldlab/result_io/result_manifest.h`、`src/result_io/result_manifest.cpp`、`tests/result_io/result_manifest_test.cpp` 实现 `contracts/result-manifest.schema.json` 对应模型、主次版本和坐标约定校验
- [ ] T030 [P] [US2] 在 `src/result_io/deviation_csv.cpp`、`tests/result_io/deviation_csv_test.cpp` 实现 `point_index,deviation` 写读、顺序、长度和非有限值检查
- [ ] T031 [US2] 在 `src/result_io/result_package_writer.cpp`、`tests/result_io/result_package_writer_test.cpp` 实现安全相对路径、临时目录、产物校验和 manifest 最后发布，不写重复 aligned 点云
- [ ] T032 [US2] 在 `src/result_io/result_package_reader.cpp`、`tests/result_io/result_package_reader_test.cpp` 实现合法读取、未知可选字段、未知主版本、缺失文件、大小/点数和关联错误
- [ ] T033 [US2] 在 `src/cli/validate_result_command.cpp`、`tests/cli/validate_result_command_test.cpp` 实现 `validate-result` 和契约错误退出码
- [ ] T034 [P] [US2] 在 `examples/expected-results/known-alignment/` 和 `tests/result_io/simscope_consumer_contract_test.cpp` 建立 golden 结果包及不链接 Algorithms 的消费者契约测试
- [ ] T035 [US2] 在 `docs/formats/fieldlab-result-v1.md`、`docs/reviews/m2-simscope-contract.md` 记录坐标、矩阵、点索引、兼容策略和 SimScope 使用方式，完成 M2 导师审查

**阶段门禁**：结果包 v1 可被独立消费者读取；后续 SimScope 规格可以开始，但本清单仍不实现 UI。

---

## Phase 5：用户故事 3——固定点云预处理（P3）

**目标**：实现类型明确的体素降采样和基础半径离群点过滤，输出可见点云和测量数据。

**独立验收**：规则点集/负坐标/边界点和已知离群点测试通过；`preprocess` 输出可被查看并记录点数变化。

- [ ] T036 [P] [US3] 在 `include/fieldlab/workflow/analysis_options.h`、`src/workflow/analysis_options.cpp`、`tests/workflow/analysis_options_test.cpp` 实现 VoxelGridOptions/RadiusOutlierOptions 的类型、默认值和前置校验
- [ ] T037 [US3] 在 `include/fieldlab/algorithms/voxel_grid.h`、`src/algorithms/preprocessing/voxel_grid.cpp`、`tests/algorithms/voxel_grid_test.cpp` 实现 floor 负坐标索引、质心代表、确定顺序、重复点和非法尺寸测试
- [ ] T038 [US3] 在 `include/fieldlab/algorithms/radius_outlier_filter.h`、`src/algorithms/preprocessing/radius_outlier_filter.cpp`、`tests/algorithms/radius_outlier_filter_test.cpp` 实现小规模基础过滤、邻居不含自身、空结果和非法参数测试
- [ ] T039 [P] [US3] 在 `src/io/config/analysis_config_json.cpp`、`include/fieldlab/io/analysis_config_json.h`、`tests/io/analysis_config_json_test.cpp` 实现 `contracts/analysis-config.schema.json` 的严格配置解析
- [ ] T040 [US3] 在 `include/fieldlab/workflow/preprocess_point_cloud.h`、`src/workflow/preprocess_point_cloud.cpp`、`tests/workflow/preprocess_point_cloud_test.cpp` 编排固定“体素→过滤”顺序、阶段耗时和失败短路
- [ ] T041 [US3] 在 `src/cli/preprocess_command.cpp`、`tests/cli/preprocess_command_test.cpp` 实现 `preprocess` 命令和参数/文件/输出错误映射
- [ ] T042 [P] [US3] 在 `examples/data/grid-with-outliers.xyz`、`examples/configs/preprocessing.json`、`tests/cli/m3_preprocess_workflow_test.cpp` 建立可生成真值和端到端场景
- [ ] T043 [US3] 在 `benchmarks/algorithms/preprocessing_benchmark.cpp`、`benchmarks/datasets/preprocessing_cases.json` 建立 1 万/10 万点 Release 基线，验证结果正确后记录中位数与规模趋势
- [ ] T044 [US3] 在 `docs/performance/m3-preprocessing-baseline.md`、`docs/reviews/m3-preprocessing.md` 解释复杂度、数据布局、性能和限制，完成 M3 导师审查

**阶段门禁**：预处理产生新 geometry_id，旧偏差不可复用；性能结论有参考机和数据上下文。

---

## Phase 6：用户故事 4——配准与偏差结果（P4）

**目标**：完成可解释的点到点 ICP、最近邻偏差和固定 analyze 工作流，生成 SimScope 可展示的最终结果。

**独立验收**：已知变换点云对恢复到阈值内；退化/不收敛明确失败；偏差索引与 measured 点云一致。

- [ ] T045 [P] [US4] 在 `include/fieldlab/algorithms/brute_force_nearest_neighbor.h`、`src/algorithms/registration/brute_force_nearest_neighbor.cpp`、`tests/algorithms/brute_force_nearest_neighbor_test.cpp` 实现小型真值 oracle、并列规则、距离上限和空参考测试
- [ ] T046 [P] [US4] 在 `include/fieldlab/algorithms/rigid_transform_solver.h`、`src/algorithms/registration/rigid_transform_solver.cpp`、`tests/algorithms/rigid_transform_solver_test.cpp` 使用 Eigen SVD 实现恒等、平移、旋转、噪声、反射修正和退化点集测试
- [ ] T047 [US4] 在 `include/fieldlab/core/registration_result.h`、`src/core/registration_result.cpp`、`tests/core/registration_result_test.cpp` 实现收敛标志、终止原因、迭代/对应数和 RMSE 不变量
- [ ] T048 [US4] 在 `include/fieldlab/algorithms/point_to_point_icp.h`、`src/algorithms/registration/point_to_point_icp.cpp`、`tests/algorithms/point_to_point_icp_test.cpp` 实现 ICP 迭代、初值、对应距离、变换/RMSE 停止条件和真值恢复
- [ ] T049 [US4] 在 `tests/algorithms/point_to_point_icp_failure_test.cpp` 与 `src/algorithms/registration/point_to_point_icp.cpp` 完成无对应、对应不足、退化、数值失败和最大迭代终止语义
- [ ] T050 [US4] 在 `include/fieldlab/algorithms/nearest_point_deviation.h`、`src/algorithms/deviation/nearest_point_deviation.cpp`、`tests/algorithms/nearest_point_deviation_test.cpp` 实现 measured 变换后查询、无符号距离、最大搜索距离和 min_valid_ratio
- [ ] T051 [US4] 在 `include/fieldlab/workflow/analysis_request.h`、`include/fieldlab/workflow/analyze_point_clouds.h`、`src/workflow/analyze_point_clouds.cpp`、`tests/workflow/analyze_point_clouds_test.cpp` 编排“预处理→配准→偏差”，不读取文件且失败不产生完整结果
- [ ] T052 [US4] 在 `src/cli/analyze_command.cpp`、`tests/cli/analyze_command_test.cpp` 实现 `analyze` 文件编排、固定配置、退出码和成功摘要
- [ ] T053 [US4] 在 `src/result_io/result_package_writer.cpp`、`tests/result_io/full_analysis_result_package_test.cpp` 扩展完整配准/偏差 manifest，验证 measured/reference/transform/deviation/timings 一致
- [ ] T054 [P] [US4] 在 `examples/data/icp-measured.ply`、`examples/data/icp-reference.ply`、`examples/configs/icp-known-transform.json` 建立可复现成功案例及阈值说明
- [ ] T055 [P] [US4] 在 `examples/data/icp-degenerate-measured.ply`、`examples/data/icp-degenerate-reference.ply`、`tests/cli/m4_analysis_failure_test.cpp` 建立退化/失败场景并验证不发布 manifest
- [ ] T056 [US4] 在 `tests/cli/m4_analysis_workflow_test.cpp` 端到端验证 analyze、validate-result、偏差行数、变换方向及 SimScope golden fixture
- [ ] T057 [US4] 在 `benchmarks/algorithms/registration_benchmark.cpp` 记录暴力最近邻/ICP 在小型数据的规模曲线，明确不适用范围并为 nanoflann 决策提供数据
- [ ] T058 [US4] 在 `docs/algorithms/point-to-point-icp.md`、`docs/reviews/m4-registration-deviation.md` 解释数学、终止原因、真值误差、复杂度和限制，完成 M4 导师审查

**阶段门禁**：FieldLab 完成固定核心工作流；不因算法退出正常而忽略配准未收敛；不声称有符号/点到网格偏差。

---

## Phase 7：用户故事 5——正确性与性能工程证据（P5）

**目标**：建立按算法区分的可复现性能基线和可选成熟实现对照，证明而非宣传性能。

**独立验收**：所有报告可从固定生成器和命令复现；优化前后保留正确性 oracle；未达标项有明确决策。

- [ ] T059 [P] [US5] 在 `benchmarks/workflow/basic_pipeline_benchmark.cpp`、`benchmarks/datasets/basic_pipeline_cases.json` 建立 10 万/50 万点“导入→摘要→变换→写出”基线及结果正确性检查
- [ ] T060 [P] [US5] 在 `tests/io/resource_limit_test.cpp`、`tests/algorithms/resource_limit_test.cpp` 覆盖巨大点数、乘法溢出、内存分配拒绝和安全失败
- [ ] T061 [US5] 在 `docs/decisions/nearest-neighbor-scaling.md` 根据 T057 profiler/Benchmark 决定是否引入 nanoflann；若达到门槛，在 `src/algorithms/registration/nanoflann_nearest_neighbor.cpp` 与 `tests/algorithms/nanoflann_nearest_neighbor_test.cpp` 实现并保持暴力 oracle 对照，否则记录延期理由
- [ ] T062 [US5] 在 `docs/decisions/pcl-integration.md` 评审是否已有真实第二配准实现和岗位价值；若批准，在 `src/integrations/pcl/pcl_registration.cpp` 与 `tests/integrations/pcl_registration_test.cpp` 增加可选 PCL 对照并确保默认构建关闭，否则明确延期
- [ ] T063 [P] [US5] 在 `tools/ci/run-quality-gates.sh` 串联格式检查、严格警告、clang-tidy、单元/契约/端到端测试和 ASan/UBSan，本地执行结果写入 `docs/reviews/quality-gates.md`
- [ ] T064 [US5] 在 `docs/performance/fieldlab-v1-baseline.md` 汇总硬件、编译器、数据、参数、重复统计、峰值内存、复杂度曲线和性能目标达成情况
- [ ] T065 [US5] 在 `docs/development/code-review-checklist.md` 建立 Google C++、所有权、数值、错误、测试、性能、契约和范围控制审查清单
- [ ] T066 [US5] 在 `docs/reviews/m5-engineering-evidence.md` 复核每个核心算法的真值/边界/失败证据、优化前后正确性和面试讲解材料，完成 M5 导师审查

**阶段门禁**：PCL/nanoflann 由证据触发而非默认必做；任何性能结论都能复现。

---

## Phase 8：收敛与交付

**目的**：完成跨平台、文档、契约和最终验收，不新增功能范围。

- [ ] T067 [P] 在 `.github/workflows/ci.yml` 配置 Linux GCC/Clang 构建、测试、格式、静态分析和 Sanitizer 矩阵，并与 `tools/ci/run-quality-gates.sh` 保持一致
- [ ] T068 [P] 在 `CMakePresets.json`、`.github/workflows/ci.yml`、`docs/development/windows-build.md` 增加 Windows MSVC x64 构建验证，修复但不掩盖平台警告差异
- [ ] T069 [P] 在 `tests/result_io/path_safety_test.cpp`、`tests/result_io/forward_compatibility_test.cpp` 完成路径逃逸、未知可选字段、未知 minor/major 和损坏结果目录测试
- [ ] T070 [P] 在 `docs/architecture/fieldlab-core-v1.md`、`docs/formats/fieldlab-result-v1.md` 更新最终 Target 依赖、两种 SimScope 集成、状态机结论和结果契约
- [ ] T071 在 `README.md` 和 `specs/001-fieldlab-point-cloud-core/quickstart.md` 对齐最终构建、MVP、analyze、validate-result、已知限制和文档导航，并逐条实际执行 quickstart
- [ ] T072 在 `docs/releases/fieldlab-v1-readiness.md` 建立 FR-001..FR-032、NFR-001..NFR-010、SC-001..SC-012 到测试/报告/产物的追溯矩阵
- [ ] T073 在 `docs/reviews/fieldlab-v1-final-review.md` 完成 Constitution、范围、全量测试、Sanitizer、静态分析、性能、Windows、许可证、结果包和 SimScope 契约最终审查

---

## 依赖与执行顺序

### 阶段依赖

```text
M0 工程基线
    ↓
共享领域基础
    ↓
US1 / M1 MVP 数据闭环
    ↓
US2 / M2 SimScope 结果契约
    ↓
US3 / M3 预处理
    ↓
US4 / M4 配准与偏差
    ↓
US5 / M5 工程证据
    ↓
收敛与交付
```

### 关键前置关系

- T011 依赖 T009/T010；T012 依赖 T009。
- T020 依赖 T017/T018；T023 依赖 T019/T021/T022。
- T031 依赖 T027–T030；T034 依赖 T031/T032。
- T040 依赖 T036–T039；T041 依赖 T040。
- T048 依赖 T045–T047；T051 依赖 T036/T040/T048/T050。
- T053 依赖 T029–T032 和 T051；T056 依赖 T052–T055。
- T061/T062 必须在 T057 有数据且 M4 审查完成后决策。

## 可并行机会

- M0 的 presets、依赖、质量工具和代码规范文档可并行。
- 共享基础的 Error、Point3d/Coordinate、AABB 可并行，PointCloud 随后收敛。
- US1 的合成生成器、XYZ I/O、PLY 读取和变换算法可在接口约定后并行。
- US2 的 DeviationField、CSV I/O 和 schema 模型可并行，结果包 Writer/Reader 随后收敛。
- US4 的最近邻 oracle 和 SVD 求解器可并行，ICP 依赖两者。
- 最终阶段 Linux CI、Windows 验证、兼容/路径测试和架构文档可并行。

## 实施策略

### MVP 优先

1. 完成 T001–T014，证明工程和领域基础可靠。
2. 完成 T015–T026，交付真正可见、可测试的 M1 MVP。
3. **停止并审查**：未通过 M1，不开始体素、ICP、PCL 或 SimScope UI。
4. 完成 T027–T035 后，未来可另开 SimScope 点云显示规格，不必等待 FieldLab 全部完成。

### 逐 Task 导师审查材料

每次提交以下五项：

1. Task ID 和对应 diff/commit。
2. 实际执行的测试/构建命令及结果。
3. 对所有权、数值公式或 CMake 依赖的自己的解释。
4. 一个采用方案与替代方案的取舍。
5. 一个仍不确定或希望导师重点检查的问题。

### 范围止损

- 卡住时先缩小数据或采用真值 oracle，不新增框架。
- 在 M4 前不接入 PCL；在实测前不接入 nanoflann。
- FieldLab 不实现 Qt/OpenGL；SimScope 不在本任务清单中偷偷启动。
- SurfaceMesh、OBJ 算法和点到网格偏差另立规格。
- 只有真实取消/并发/Worker 需求出现，才重新评审状态机。

## 任务统计

| 阶段 | 范围 | 数量 |
|---|---:|---:|
| M0 工程基线 | T001–T007 | 7 |
| 共享领域基础 | T008–T014 | 7 |
| US1 / M1 MVP | T015–T026 | 12 |
| US2 / M2 契约 | T027–T035 | 9 |
| US3 / M3 预处理 | T036–T044 | 9 |
| US4 / M4 配准偏差 | T045–T058 | 14 |
| US5 / M5 工程证据 | T059–T066 | 8 |
| 收敛与交付 | T067–T073 | 7 |
| **合计** | **T001–T073** | **73** |
