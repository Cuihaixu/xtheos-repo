# 生命周期、模块嵌套、作用域与 caseId 推导

## 1. 完整生命周期执行顺序

同一模块下的用例按 `caseId` 字典序执行；每个用例都创建**全新独立实例**：

1. **前置依赖预检（`spec.requirements`）**
   - 在模块 `+setUp` **之前**执行；任一依赖不满足直接记为 `SKIP`（不触发 `+setUp` 与 `-setUp`）。
   - 支持：`XTRequireApp(bundleID)`（优先向 `iagentd` 特权查询，回退 `LSApplicationWorkspace`）、`XTRequireDeb(pkgID, constraint)`（支持 Debian 版本比较与 `xtheos_jbroot`）、`XTRequireFile(path)`、`XTRequireCustom(desc, block)`。
2. **模块级 `+setUp`**（延迟触发：仅当本模块至少有 1 条用例通过依赖预检时执行，每模块只执行一次，按 **父模块 → 子模块** 顺序）。
3. **实例级 `-setUpWithError:`**（返回 `NO` 记为 `FAIL`，跳过 `-setUp` 和 `-test`，仍执行 `tearDown`）。
4. **实例级 `-setUp`**。
5. **用例主体 `-test`**（若配置了 `spec.remoteIdentifier` 且未重写 `-test`，自动执行 Conduit 4 阶段远程测试）。
6. **实例级 `-tearDown`**（无论通过、失败还是跳过都会执行）。
7. **实例级 `-tearDownWithError:`**（无论通过、失败还是跳过都会执行；返回 `NO` 记为 `FAIL`）。
8. **模块级 `+tearDown`**（仅对成功执行过 `+setUp` 的模块执行，按 **子模块 → 父模块** 逆序清理）。

## 2. 模块类与用例类互斥规则

- 直接实现 `+configureModule:` 的类视为**模块类**；不可同时实现 `-test`（否则 `test check` 报 `test/module-case-conflict`，退出码 `100`）。
- 子类继续实现 `+configureModule:` 即形成嵌套子模块，路径自动拼接（如 `aweme` → `aweme/feed`）。
- 直接继承 `XTTestCase`（无模块祖先）的用例归入默认模块（命令名，如 `rex`）。

## 3. `caseId` 自动推导与 `classPrefix`

1. 若用例类实现了 `+ (nullable NSString *)caseName`，直接使用返回值。
2. 否则按以下顺序推导：
   - 若所属模块（或任意祖先模块）配置了 `module.classPrefix`（如 `@"Rex"`），先剥离类名前缀；
   - 剥离末尾 `Test` 或 `Tests` 后缀；
   - 驼峰转 kebab-case（兼容缩写如 `HTTPRequest` → `http-request`）；
   - 尝试剥离完整扁平模块路径前缀（如 `rex-trace-`）或末段模块名前缀（如 `trace-`）。
   - 例：`RexTraceLimitsTest`（模块 `rex/trace`，`classPrefix = @"Rex"`）→ `limits`（完整路径 `rex/trace/limits`）。

## 4. 作用域（`XTTestScope`）

| 枚举 | 行为 |
| --- | --- |
| `XTTestScopePublic`（默认） | 本地终端与 `iagent` / MCP 均可见可跑 |
| `XTTestScopeIagent` | 仅 `iagent`（带 `--xt-iagent` / `--xt-caller=iagent` / `IAGENT_CALLER`）可见可跑 |
| `XTTestScopeLocal` | 仅本地终端可见可跑 |
| `XTTestScopeArchived` | 归档，不导出、不执行 |

模块与用例同时设置作用域时取更严格；若出现 `iagent` 与 `local` 冲突，自动降级为 `archived` 并在 `test check` 给出 `test/scope-conflict` 警告。
