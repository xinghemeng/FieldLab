# CLI 契约：FieldLab Core v1

> **文档定位**：FieldLab CLI 的用户可观察接口契约。
> **文档作用**：固定命令、参数责任、输出通道和退出码，供 CLI 实现、端到端测试和脚本使用。
> **非目标**：CLI 不是通用算法调度器，也不承诺动态插件或任意 pipeline。

## 1. 全局规则

```text
fieldlab [--output-format human|json] <command> [参数]
```

- `stdout`：命令结果摘要；JSON 模式输出一个完整 JSON 文档。
- `stderr`：诊断、警告和可选进度，不得破坏 stdout 的机器可读性。
- 所有命令支持 `--help`。
- `fieldlab --version` 输出程序版本、构建类型和结果契约版本。
- 默认禁止覆盖已有输出；允许覆盖必须显式传入 `--overwrite`。

## 2. 退出码

| 代码 | 含义 |
|---:|---|
| 0 | 操作成功 |
| 2 | 命令使用、缺少参数或参数范围错误 |
| 3 | 输入文件、点云格式、配置或结果契约错误 |
| 4 | 算法处理失败或配准未收敛 |
| 5 | 输出目录、写入或结果发布失败 |
| 10 | 未预期内部错误 |

## 3. inspect

```text
fieldlab inspect <point-cloud> --unit <millimeter|meter|unitless> [--frame <id>]
```

返回：格式、点数、AABB、质心、单位、坐标系和警告。只读取和校验，不修改数据。

## 4. generate

```text
fieldlab generate <cube|grid> --count <n> --seed <seed> --unit <unit> --output <path>
```

生成可复现点云和同名描述 JSON。`seed` 在生成器不使用随机行为时仍可记录但不影响结果。

## 5. transform

```text
fieldlab transform <input> --transform <transform.json> --output <output.ply>
```

应用 source→target 刚体变换，写出新点云并返回输入/输出摘要。不得覆盖输入。

## 6. preprocess

```text
fieldlab preprocess <input> --config <analysis-config.json> --output <output.ply>
```

只执行配置中启用的体素和半径过滤，不执行配准/偏差。返回参数、点数变化和阶段耗时。

## 7. analyze

```text
fieldlab analyze --measured <file> --reference <file>
  --config <analysis-config.json> --output <result-directory>
```

执行固定流程：读取/校验 → 可选预处理 → 配准 → 最近邻偏差 → 指标 → 结果包。配置不允许定义任意步骤。

成功时 stdout 至少返回结果目录、manifest 路径、估计变换、配准终止原因、RMSE 和偏差摘要。

## 8. validate-result

```text
fieldlab validate-result <result-directory>
```

只验证契约版本、必需字段、安全相对路径、文件存在/大小、点数和偏差关联，不重新运行算法。

## 9. 稳定性规则

- v1 主版本内保留命令名称、退出码类别和 JSON 输出既有字段语义。
- 次版本可新增可选参数/字段，但不得改变默认处理含义。
- 删除命令、改变变换方向、偏差关联或退出码类别必须提升主版本。

