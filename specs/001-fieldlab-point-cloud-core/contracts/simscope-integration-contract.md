# FieldLab—SimScope 集成契约

> **文档定位**：FieldLab Core 与未来 SimScope 的跨项目边界说明。
> **文档作用**：保证两者当前分开开发但不会形成孤立项目；规定离线结果包和后期进程内调用的责任边界。
> **适用范围**：FieldLab v1 与 SimScope 首个点云显示/偏差云图垂直切片。

## 1. 离线结果包集成

FieldLab 是结果包生产者，SimScope 是消费者。SimScope 必须能够在不链接 `fieldlab_algorithms` 的情况下读取：

- `geometry/measured.ply`：预处理后的待测点云，仍处于 measured 坐标系；
- `geometry/reference.ply`：参考点云，处于 reference 坐标系；
- `measured_to_reference`：清单中的 source→reference 变换；
- `fields/deviation.csv`：按 measured 点索引关联的无符号偏差；
- 对齐方式；使用 ICP 时还包含配准终止原因、迭代数、RMSE、点数和阶段耗时。

SimScope 渲染约定：

- 配准前显示 measured 的单位矩阵。
- 配准后对同一 measured GPU buffer 应用 `measured_to_reference`。
- 偏差颜色按 measured 顶点索引读取，不对点排序。
- reference 使用单位矩阵显示。
- FieldLab 不输出 OpenGL 矩阵类型；SimScope 自行转换为渲染数学类型。

## 2. 进程内源码级集成

后期 SimScope 可链接：

- `fieldlab_core`
- `fieldlab_algorithms`
- `fieldlab_workflow`
- `fieldlab_io`（需要直接打开点云时）
- `fieldlab_result_io`（需要加载/保存结果包时）

SimScope 不链接 `fieldlab_cli`、测试生成器、Benchmark 或可选 PCL 对照程序。

当前仅保证源码级 API 和 CMake Target 集成，不承诺跨编译器/跨版本稳定 ABI。

## 3. 线程和状态责任

- FieldLab 算法不得触碰 Qt 对象或 UI 线程。
- SimScope Controller 负责将 workflow 调用放入后台线程，并把不可变结果转交 UI。
- 进度、取消、任务状态和错误展示属于 SimScope 应用层。
- FieldLab v1 仅提供 ProcessingStage/ErrorInfo；真实取消需求出现后再增加停止令牌。

## 4. 坐标与数值契约

- 右手笛卡尔坐标系。
- `p_reference = T_measured_to_reference * p_measured`。
- JSON 矩阵按行存储；SimScope 转换时不得二次转置。
- 长度单位必须相同；v1 不自动换算。
- 偏差为 reference 坐标系中的无符号欧氏距离。

## 5. 兼容规则

- 结果契约版本使用 `major.minor`。
- SimScope 必须拒绝未知 major，允许未知 minor 中的可选字段。
- FieldLab 添加 SurfaceMesh、二进制偏差或有符号偏差时，必须通过新的 artifact 类型和偏差定义表达，
  不得改变 v1 字段原义。
- 两项目共享契约 fixture，FieldLab 写入测试和 SimScope 读取测试必须使用同一组 golden results。

## 6. 错误边界

SimScope 应直接展示或翻译 FieldLab 的 code、stage、message 和 context；不得只显示“加载失败”。
结果包校验失败时不得把部分几何/偏差作为完整分析结果加入场景。
