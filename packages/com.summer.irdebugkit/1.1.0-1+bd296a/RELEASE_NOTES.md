# IRDebugKit 1.1.0

## 新功能
- 新增进程内调试代理 `IRDebugAgent.dylib`（基于 `IREX` + `Conduit`），支持统一动态库加载抽象与断连自动清理
- 新增 `idg hook`（`func` 插桩、`rebind` 按模块桩重绑定、`patch`/`unpatch` 代码热补丁），支持 `--from` / `--match-reg` / `--match-str` / `--match-hex` / `--set` / `--regs` / `--bt` / `--dump` 与 JS API
- 新增 `idg memory monitor start|stats` 与 `idg memory lookup`（L1 零注入查 stack/image/vm + L2 堆分配调用栈反查）
- 新增 `idg trace sample`（零注入高频调用栈采样与热点函数排行）
- 新增 `idg trace exec` 执行流追踪：
  - L1 `--engine hw`（零注入 ARM64 硬件断点 + 单步，支持条件触发、智能跳过子调用、独占指令对保护与内存读写采集）
  - L2 `--engine stalker | qbdi`（接入 `IREX` `RexTraceSession` + `RexTraceRecorder`，支持多线程原子抢占被动触发、`--call`/`--arg` 主动重放、实时进度推送与 `.rextrace` 落盘）
- 新增 `idg roothide list|status|allow|block|reset` 管理 RootHide 注入白/黑名单
- 全量迁移测试至 `XTTest` 框架，提供 `idg test` 设备端一键回归

## 改进
- 统一 `idg` CLI 过滤参数语法与 `--json` 结构化输出格式
- `IRDebugKit` L1 零注入与 L2 按需注入职责解耦，RootHide 黑名单 App 下给出明确诊断提示

## 修复
- 修复 `memory lookup` 将 `MALLOC*` 堆区误判为共享缓存镜像的问题
- 修复 `arm64e` 下堆分配栈帧含 PAC 签名位导致无法符号化的问题
- 修复 `trace exec --engine stalker` 正常返回时 `stop_reason` 误报 `interrupted` 的问题

## 升级与兼容性
- 最低部署版本 iOS 14.0，兼容 rootful / rootless / roothide 全环境
- L2 功能依赖设备端安装 `com.summer.irex` 与 `com.summer.conduit`
