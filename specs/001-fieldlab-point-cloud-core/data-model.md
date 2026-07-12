# 数据模型设计：FieldLab Core

> **文档定位**：领域数据、所有权、数值语义和跨项目关联设计。
> **文档作用**：统一 Core、Algorithms、Workflow、Result IO 和未来 SimScope 对同一数据的理解；为头文件设计、
> 序列化契约和测试不变量提供依据。
> **非目标**：不定义 Qt Model、不定义 GPU Buffer、不承诺稳定二进制 ABI。

## 1. 建模原则

- 内存模型服务数值计算，文件模型服务 FieldLab—SimScope 交换，两者通过明确转换连接。
- 点坐标使用 double；点云连续拥有位置，不为每个点单独分配内存。
- 单位、坐标系、变换方向和偏差关联属于数据语义，不得只写在注释里。
- 算法参数使用具体结构体，禁止 `map<string, any>` 式无类型参数。
- 结果对象优先值语义和移动；共享所有权必须由真实跨线程生命周期证明。
- FieldLab v1 不把运行生命周期建模为领域状态机。

## 2. Point3d

三维点值对象。

| 字段 | 类型语义 | 约束 |
|---|---|---|
| `x`、`y`、`z` | 双精度实数 | 构造/导入后必须为有限值 |

行为：向量加减、标量乘除、欧氏距离和近似相等。通用线性代数由 Eigen 完成，Point3d 不发展为完整数学库。

## 3. Aabb3d

轴对齐包围盒。

| 字段 | 类型语义 | 约束 |
|---|---|---|
| `min` | Point3d | 每个分量不大于 max |
| `max` | Point3d | 每个分量不小于 min |
| `valid` | 布尔语义 | 空点云的包围盒无效，不伪造零包围盒 |

派生值：extent、center。AABB 用于数据摘要、范围检查和未来 SimScope 自适应视图。

## 4. CoordinateMetadata

| 字段 | 说明 | v1 约束 |
|---|---|---|
| `frame_id` | 坐标系标识 | 非空；合成数据默认 `fieldlab_world` |
| `length_unit` | 长度单位 | `millimeter`、`meter`、`unitless` |
| `handedness` | 手性 | 固定 `right` |

不同长度单位不得静默计算；v1 不自动做单位换算，调用方需显式统一。

## 5. PointCloud

| 字段 | 说明 | 不变量 |
|---|---|---|
| `geometry_id` | 本次内存/结果包中的几何身份 | 非空；生成新点云时生成新身份 |
| `positions` | 连续位置数组 | 所有点有限；允许空对象存在但算法可拒绝 |
| `normals` | 可选连续法线数组 | 为空或与 positions 等长；v1 算法不依赖 |
| `coordinates` | CoordinateMetadata | 必须存在 |

派生值：point_count、AABB、centroid。过滤、降采样和任何改变点顺序/点数的操作必须产生新的
`geometry_id`，防止旧偏差错误关联。

## 6. RigidTransform

表示 measured/source 坐标系到 reference/target 坐标系的刚体变换：

```text
p_reference = R * p_measured + t
```

| 字段 | 说明 | 约束 |
|---|---|---|
| `rotation` | 3×3 双精度矩阵 | `RᵀR≈I`，`det(R)≈+1` |
| `translation` | 三维向量 | 单位与坐标元数据一致 |
| `from_frame` | 源坐标系 | 非空 |
| `to_frame` | 目标坐标系 | 非空 |

持久化约定：JSON 使用按行排列的 4×4 数组；数学仍按列向量左乘解释。组合时相邻坐标系必须匹配。

## 7. 类型明确的处理参数

### 7.1 VoxelGridOptions

| 字段 | 约束 |
|---|---|
| `enabled` | 布尔值 |
| `voxel_size` | 启用时必须大于 0 |

v1 代表点固定为体素内质心；体素索引对负坐标使用 floor 规则。

### 7.2 RadiusOutlierOptions

| 字段 | 约束 |
|---|---|
| `enabled` | 布尔值 |
| `radius` | 启用时大于 0 |
| `min_neighbors` | 启用时大于等于 1，不包含查询点自身 |

### 7.3 RegistrationOptions

| 字段 | 约束 |
|---|---|
| `enabled` | 是否运行配准 |
| `initial_transform` | from/to 必须与 measured/reference 一致 |
| `max_iterations` | 1 至项目安全上限 |
| `max_correspondence_distance` | 大于 0 |
| `transform_epsilon` | 大于 0 |
| `rmse_epsilon` | 大于等于 0 |
| `min_correspondences` | 至少满足刚体求解要求 |

### 7.4 DeviationOptions

| 字段 | 约束 |
|---|---|
| `method` | v1 为 `nearest_point`；测试可使用 `corresponding_point` |
| `max_search_distance` | 可选；存在时大于 0 |
| `min_valid_ratio` | 0 到 1 之间 |

### 7.5 AnalysisOptions

聚合上述四组固定参数，不包含步骤 ID、算法图或任意数据引用。

## 8. RegistrationTerminationReason

领域特定终止原因：

- `converged`
- `max_iterations`
- `insufficient_correspondences`
- `degenerate_geometry`
- `numerical_failure`

它描述配准算法结果，不等同于全局任务状态。

## 9. RegistrationResult

| 字段 | 说明 |
|---|---|
| `measured_to_reference` | 估计刚体变换 |
| `converged` | 是否满足成功条件 |
| `termination_reason` | 领域终止原因 |
| `iterations` | 实际迭代数 |
| `correspondence_count` | 最终有效对应数 |
| `rmse_before` | 初始对齐误差 |
| `rmse_after` | 最终对齐误差 |

`converged=false` 时工作流默认失败，不发布成功结果包。达到最大迭代数不自动代表失败或成功，最终由明确
收敛条件与终止原因决定。

## 10. DeviationField

| 字段 | 说明 | 不变量 |
|---|---|---|
| `associated_geometry_id` | 关联 measured 几何 | 必须指向当前结果中的具体 PointCloud |
| `evaluation_frame` | 计算偏差时所在坐标系 | v1 为 reference frame |
| `method` | 偏差定义 | `corresponding_point` 或 `nearest_point` |
| `values` | 非负距离数组 | 长度等于关联点云点数，或缺失值策略有明确计数 |
| `length_unit` | 距离单位 | 与 reference 兼容 |

v1 最近邻偏差流程：将 measured 点按 `measured_to_reference` 映射后查询 reference 最近点，但 values 的
索引仍对应原 `measured.ply` 点顺序。SimScope 对 measured 顶点着色时无需重排。

## 11. DeviationStatistics

字段：sample_count、valid_count、min、max、mean、standard_deviation、rmse。无有效样本时不得返回伪造的 0。

## 12. StageTimings 与 AnalysisMetrics

### StageTimings

记录已执行阶段的耗时：loading 由 CLI/IO 记录；preprocessing、registration、deviation 由 workflow 记录；
exporting 由 result_io 记录。单位统一为毫秒。

### AnalysisMetrics

- measured/reference 输入点数；
- 预处理后 measured 点数；
- 移除点数和保留比例；
- 对齐方式（已知变换或 RegistrationResult 摘要）；
- DeviationStatistics；
- StageTimings；
- 可可靠获得时的峰值内存与测量方法。

## 13. AnalysisRequest

纯内存工作流输入：

| 字段 | 说明 |
|---|---|
| `measured` | 待测点云 |
| `reference` | 参考点云 |
| `options` | AnalysisOptions |

它不包含文件路径、输出目录、CLI 标志、Qt 类型或 PCL 类型。

## 14. AnalysisResult

| 字段 | 说明 |
|---|---|
| `processed_measured` | 降采样/过滤后的 measured，仍在 measured frame |
| `reference` | 供结果包自包含的参考点云或对原输入的受控引用 |
| `alignment_method` | `known_transform` 或 `point_to_point_icp` |
| `measured_to_reference` | 对齐变换；M2 可来自已知真值，M4 可来自 ICP |
| `registration` | 使用 ICP 时存在的 RegistrationResult；已知变换结果可为空 |
| `deviation` | DeviationField |
| `metrics` | AnalysisMetrics |

AnalysisResult 不保存重复 aligned 点云。显示或下游算法通过 `processed_measured + measured_to_reference` 得到
reference 坐标下位置。

## 15. ProcessingStage

仅用于错误与未来进度信息：

- `input`
- `transform`
- `preprocessing`
- `registration`
- `deviation`
- `exporting`

不存在状态迁移表、持久化历史、暂停、重试或恢复语义。因此它不是状态机。

## 16. ErrorInfo 与 Result<T>

### ErrorInfo

| 字段 | 说明 |
|---|---|
| `code` | 稳定错误代码，如 `input.non_finite_coordinate` |
| `stage` | ProcessingStage |
| `message` | 人类可读中文说明 |
| `context` | 路径、字段、参数、期望/实际值等字符串键值 |

### Result<T>

要么持有 T，要么持有 ErrorInfo。只提供项目需要的构造、查询、取值和错误传播，不实现通用 monadic API。

## 17. ResultManifest

持久化结果包的聚合根，包含：

- 契约名称和主/次版本；
- 生产者版本和可选 Git revision；
- measured/reference 几何描述；
- 固定处理参数；
- measured→reference 变换；
- RegistrationResult 摘要；
- DeviationField 描述与统计；
- StageTimings；
- 产物相对路径、媒体类型、字节数和点数。

ResultManifest 只描述完整成功结果，不包含通用运行状态历史、质量表达式、比较状态或排行榜。

## 18. 关系图

```mermaid
classDiagram
    AnalysisRequest --> PointCloud : measured
    AnalysisRequest --> PointCloud : reference
    AnalysisRequest --> AnalysisOptions
    AnalysisResult --> PointCloud : processed_measured
    AnalysisResult --> RegistrationResult : ICP 时可选
    AnalysisResult --> RigidTransform : measured_to_reference
    AnalysisResult --> DeviationField
    AnalysisResult --> AnalysisMetrics
    RegistrationResult --> RigidTransform
    DeviationField --> PointCloud : associated geometry_id
    ResultManifest --> AnalysisResult : 持久化摘要
```

## 19. 所有权与生命周期

- PointCloud 独占其 positions/normals 缓冲；算法不保留超出调用期的借用引用。
- 预处理结果通过移动进入 AnalysisResult，避免不必要深拷贝。
- ResultManifest 只拥有元数据，几何和偏差通过结果目录安全相对路径引用。
- SimScope 离线加载后拥有自己的 CPU/GPU 数据；FieldLab 不持有其 OpenGL 生命周期。
- SimScope 进程内调用时，由其后台任务拥有 AnalysisRequest/Result，Qt UI 只消费不可变快照或安全转移结果。

## 20. 后续模型扩展

- `SurfaceMesh`、OBJ 和点到网格偏差必须以新规格加入，不在 v1 创建空字段占位。
- 有符号偏差需要参考法线/表面方向和新的偏差定义版本。
- 若未来保存点来源映射，应新增显式 index mapping artifact，不复用 geometry_id 猜测来源。
- 若 SimScope 出现异步任务，任务状态模型放在 SimScope 应用层，不修改 PointCloud/AnalysisResult 语义。
