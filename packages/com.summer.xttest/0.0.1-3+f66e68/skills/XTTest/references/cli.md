# CLI 参数、NDJSON 格式与挂载方式

## 1. 零胶水自动挂载 vs 手动挂载

### 零胶水自动挂载（推荐）
只要二进制链接了 `XTTest.framework`（且运行时 `com.summer.xtcommand >= 1.4.0`），`XTTestCommand +load` 会自动向 `XTCommand` 注册扩展器：
- 进程内 **0 条用例且 0 条校验错误**：完全静默，不出现 `test` 命令，`--xt-describe` 不含 `tests[]`。
- 进程内有业务子命令或根 `handler`：自动挂为 `test` 子命令，`--xt-describe` 输出 `testEntry: ["test"]` 及 `tests[]`。
- 进程内为空根命令（纯测试 CLI）：自动挂到根命令，`--xt-describe` 输出 `testEntry: []` 及 `tests[]`。

### 手动挂载（特殊定制或兼容旧版时）
```objc
#import <XTTest/XTTest.h>

// 挂为自定义名称的子命令（默认 @"test"）
[XTTestCommand attachToCommand:root asSubcommand:@"test"];

// 或直接挂到根命令
[XTTestCommand attachAsRoot:root];
```

## 2. 完整命令行参数

```bash
<cmd> test [MODULE] [CASES] [OPTIONS]
```

| 参数 | 说明 |
| --- | --- |
| `[MODULE]` | 可选：模块路径（匹配自身及所有子模块，如 `aweme` 会运行 `aweme/feed`） |
| `[CASES]` | 可选：逗号分隔的 `caseId` 列表（如 `parse-feed,like-video`） |
| `--skip <CASE>` | 排除指定用例（支持逗号分隔或多次指定） |
| `-k, --filter <PATTERN>` | 跨模块筛选：支持通配符（`trace*`）、子串、或 `#tag`（逗号分隔为 OR 关系） |
| `--repeat <N>` | 重复运行 `N` 轮（默认 `1`，用于复现偶发竞态/稳定性压测） |
| `-x, --fail-fast` | 遇到首条失败用例后立即中止剩余用例与轮次（仍执行已启动模块的 `+tearDown`） |
| `-v, --verbose` | 逐条打印 `PASS` / `FAIL` / `SKIP`、用例路径、耗时与简介 |
| `--json` | 输出 NDJSON 流式事件（每行一个 JSON 对象，不转义 `/`） |

### 子命令
- `list`：按模块树列出可见用例、依赖与远端标识（不执行）
- `info <MODULE> <CASE>`：打印单条用例完整规格（简介/功能/思路/预期/依赖/远端）
- `check`：静态体检必填字段、模块/用例冲突、重名与依赖合法性（全过返回 `0`，有错返回 `100`）
- `exportcache`：输出与 `--xt-describe` 一致的 `tests[]` / `modules[]` / `errors[]` JSON

## 3. `--json` NDJSON 事件格式

每行一条 JSON 事件，包含无浮点尾数的 `duration`（秒）和整数 `duration_ms`（毫秒）：

```json
{"event":"suite_start","total":2}
{"event":"module_start","module":"rex/trace"}
{"event":"case_start","module":"rex/trace","id":"limits","summary":"验证多块/跨方法上限"}
{"event":"case_finish","module":"rex/trace","id":"limits","summary":"验证多块/跨方法上限","status":"passed","duration":0.025,"duration_ms":25}
{"event":"module_finish","module":"rex/trace"}
{"event":"suite_finish","passed":2,"failed":0,"skipped":0,"duration":0.031,"duration_ms":31,"ok":true}
```
