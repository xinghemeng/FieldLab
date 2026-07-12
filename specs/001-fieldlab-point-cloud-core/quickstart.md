# 快速验收指南：FieldLab Core

> **文档定位**：端到端构建与功能验收指南（Speckit Plan 产物）。
> **文档作用**：定义各里程碑实现后必须能够运行的命令、预期结果和失败行为；当前尚未编码，因此命令在
> 对应 Task 完成前预期不存在或测试失败。
> **主要读者**：开发者、导师/代码审查者、CI 维护者。

## 1. 前置环境

- 64 位 Linux。
- 支持 C++20 的 GCC 或 Clang。
- CMake、Ninja、vcpkg。
- Debug、ASan/UBSan、Release 三套构建预设。

## 2. 配置、构建与测试

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

预期：Core、Algorithms、IO、Workflow、Result IO、CLI、Tests 和 Benchmark 目标按配置成功构建；源码目录
不出现构建产物。

## 3. Sanitizer 验证

```bash
cmake --preset asan-ubsan
cmake --build --preset asan-ubsan
ctest --preset asan-ubsan --output-on-failure
```

预期：全部测试通过，无 ASan/UBSan 报告。

## 4. M1：生成并检查点云

```bash
build/dev/bin/fieldlab generate cube --count 1000 --seed 42 \
  --unit millimeter --output build/demo/cube.xyz

build/dev/bin/fieldlab inspect build/demo/cube.xyz \
  --unit millimeter --frame fieldlab_world --output-format json
```

预期：生成结果和描述文件可重复；inspect 的点数、包围盒和质心与生成参数一致；stdout 为单个合法 JSON。

## 5. M1：应用已知刚体变换

```bash
build/dev/bin/fieldlab transform build/demo/cube.xyz \
  --transform examples/configs/known-transform.json \
  --output build/demo/cube-transformed.ply
```

预期：点数不变，坐标和包围盒与真值一致；输出 PLY 可被通用查看器打开；输入文件未被覆盖。

## 6. M1：验证损坏输入

```bash
build/dev/bin/fieldlab inspect tests/fixtures/point-cloud/truncated.ply \
  --unit millimeter --output-format json
```

预期：退出码 3；stderr 包含错误 code、input stage 和路径；不产生成功输出。

## 7. M2：生成并验证 SimScope 结果包

```bash
ctest --preset dev -R result_package --output-on-failure
build/dev/bin/fieldlab validate-result examples/expected-results/known-alignment
```

预期：结果包写入/读取契约测试通过；golden 目录包含 manifest、measured/reference PLY 和 deviation CSV，
不包含重复 aligned PLY；validate-result 确认变换方向、单位、路径和偏差—measured 索引关联。该阶段不要求
ICP 或最终 analyze 命令已经完成。

## 8. M3：预处理

```bash
build/dev/bin/fieldlab preprocess examples/data/grid-with-outliers.xyz \
  --config examples/configs/preprocessing.json \
  --output build/demo/grid-filtered.ply
```

预期：体素和过滤真值断言通过；输出点数、保留比例、包围盒和阶段耗时被记录；重复运行结果一致。

## 9. M4：配准与偏差

```bash
build/dev/bin/fieldlab analyze \
  --measured examples/data/icp-measured.ply \
  --reference examples/data/icp-reference.ply \
  --config examples/configs/icp-known-transform.json \
  --output build/results/icp-known-transform
```

预期：配准收敛；估计旋转、平移和 RMSE 在案例阈值内；deviation.csv 行数与 measured.ply 点数一致；
SimScope 契约 fixture 测试可读取该目录。

## 10. M4：配准失败

```bash
build/dev/bin/fieldlab analyze \
  --measured examples/data/icp-degenerate-measured.ply \
  --reference examples/data/icp-degenerate-reference.ply \
  --config examples/configs/icp-known-transform.json \
  --output build/results/icp-degenerate
```

预期：退出码 4；终止原因为 insufficient_correspondences、degenerate_geometry 或 numerical_failure；
不得发布完整 manifest。

## 11. M5：性能基线

```bash
cmake --preset release
cmake --build --preset release
ctest --preset release -L benchmark --output-on-failure
```

预期：报告明确记录硬件、系统、编译器、构建模式、数据生成参数、点数、算法参数、预热、重复次数、
中位数/p95、峰值内存方法和已知噪声；分别评价 I/O/变换、体素/过滤和最近邻/ICP，不混为一个指标。

## 12. 契约入口

- [CLI 契约](contracts/cli-contract.md)
- [固定分析配置 Schema](contracts/analysis-config.schema.json)
- [结果清单 Schema](contracts/result-manifest.schema.json)
- [FieldLab—SimScope 集成契约](contracts/simscope-integration-contract.md)
- [数据模型](data-model.md)
