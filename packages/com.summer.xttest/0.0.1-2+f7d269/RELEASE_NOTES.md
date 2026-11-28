# XTTest 0.0.1

## 新功能
- 新增 `XTTestRemote.framework`（`com.summer.xttest-remote`，仅依赖 `Conduit`）：提供 XCTest 风格全套断言宏、异常六种断言、`XTSkip*` / `XTWarn` / `XTExpectFailure`、`XTTestExpectation` / `XTPredicateExpectation` / `XTWaiter`、`XTAttachment` 以及 Tweak 侧 `XTRemoteCase`（反射注册全局 Conduit 服务 `xttest.<remoteIdentifier>`）
- 新增 `XTTest.framework`（`com.summer.xttest`，强依赖 `XTCommand` + `XTTestRemote`）：提供一类一用例的 `XTTestCase`、继承式嵌套模块树（`+configureModule:`）、`XTModuleSpec` / `XTTestSpec` 必填校验、`XTRequirement` 环境依赖预检（`App` / `Deb` / `File` / `Custom`）、`XTTestRunner` 与终端/NDJSON 观察者、Conduit 四阶段远程驱动与崩溃 `.ips` 自动收集
- 实现 `XTCommand` 零胶水隐式自动挂载 `test` 命令族（`run` / `list` / `info` / `check` / `exportcache`）与 `--xt-describe tests[]` 导出

## 改进
- 采用单向双库架构，确保 Tweak 宿主进程零 `XTCommand` 依赖，同时复共享断言与异步核心零代码重复
- 规避 C++20/Objective-C++ `requires` 关键字冲突，统一使用 `spec.requirements` 属性（JSON 导出键保持 `"requires"`）

## 修复
- 修复工程初始模板中 `rootful` / `roothide` 打包目标 `XTHEOS_ENV` 配置偏差

## 升级与兼容性
- 最低系统部署版本锁定为 iOS 14.0，兼容 rootful / rootless / roothide 全越狱环境
- `XTTestRemote` 依赖 `com.summer.conduit (>= 0.2.4)`；`XTTest` 依赖 `com.summer.xtcommand (>= 1.3.0)`、`com.summer.xttest-remote (>= 0.0.1)` 与 `com.summer.conduit (>= 0.2.4)`
