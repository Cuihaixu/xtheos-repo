---
name: xttest
description: XTTest 与 XTTestRemote——越狱设备端测试框架（对齐 XCTest 心智，CLI 侧强依赖 XTCommand 自动挂载 test 命令族与 --xt-describe tests[]，Tweak/RootApp/Daemon 侧仅链 XTTestRemote + Conduit 跑进程内远程用例）。写设备端单元测试、模块基类嵌套、classPrefix、XTTestSpec 必填元数据、requires 环境依赖、XTAssert*/XTTestExpectation 异步等待、XT_DEFINE_TEST_CASE 轻量宏、或 XTRemoteCase 进程内测试时使用。按需读 references/: assert / lifecycle / cli。
---

# XTTest / XTTestRemote

越狱设备端测试框架，分两个单向依赖动态库：
- **`XTTest.framework`**（CLI 侧，依赖 `XTCommand >= 1.4.0` + `XTTestRemote`）：`#import <XTTest/XTTest.h>`，Other Linker Flags 加 `-framework XTTest`；`XTHEOS_PACKAGE_DEPENDS` 加 `com.summer.xttest`。
- **`XTTestRemote.framework`**（Tweak / Root App / Daemon 侧，仅依赖 `Conduit`，零 `XTCommand`）：`#import <XTTestRemote/XTTestRemote.h>`，Other Linker Flags 加 `-framework XTTestRemote`；`XTHEOS_PACKAGE_DEPENDS` 加 `com.summer.xttest-remote`。

## 1. CLI 侧写法（一类一用例 + 零胶水自动挂载）

不需要在 `main()` 里写任何测试注册代码：只要链接 `XTTest`（配合 `XTCommand >= 1.4.0`）并编入至少 1 个 `XTTestCase` 子类，`XTCommandMain` 会自动挂出 `test` 子命令（空根纯测试 CLI 自动挂根）并把 `tests[]` 导出进 `--xt-describe`。没有测试用例时 `test` 完全不显示。

```objc
#import <XTTest/XTTest.h>

@interface RexModule : XTTestCase @end
@implementation RexModule
+ (void)configureModule:(XTModuleSpec *)module {
    module.name        = @"rex";          // 必填（小写字母/数字/-）
    module.summary     = @"IREX 核心测试"; // 必填（缺报定义错误 100）
    module.classPrefix = @"Rex";          // 选填：推导 caseId 前先剥离工程类前缀（子模块自动继承）
}
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;       // 操作类模块推荐设 NO（默认 YES）
}
@end

@interface RexParseFeedTest : RexModule @end
@implementation RexParseFeedTest
- (void)configure:(XTTestSpec *)spec {
    // 4 个必填（缺任一 → test check / --xt-describe 退出码 100）
    spec.summary  = @"解析首页 Feed";
    spec.purpose  = @"验证模型反序列化";
    spec.approach = @"喂入样例 JSON → 解析 → 校验字段";
    spec.expect   = @"返回非空且字段一致";
    // OC 属性名为 requirements（避开 C++20 关键字 requires）；JSON 导出键为 "requires"
    spec.requirements = @[ XTRequireFile(@"/var/mobile/Library/Caches/sample.json") ];
    spec.tags = @[ @"smoke" ];
}
- (void)test {
    XTAssertEqual(1 + 1, 2);
}
@end
```

### 轻量单测宏（适合纯 C 库批量单测）

若不需要自定义 `-setUp` / `requirements` / `tags`，可用 `XT_DEFINE_TEST_CASE` 减少样板代码（仍保持一类一用例隔离与 4 个必填字段）：

```objc
XT_DEFINE_TEST_CASE(RexTraceLimitsTest, RexModule,
                    @"验证缓冲区上限", @"防越界写入", @"写入超限数据", @"自动截断不崩溃") {
    XTAssertEqual(rex_trace_write_overflow(), 0);
}
@end
```

## 2. Tweak / Root App 进程内远程测试（`XTRemoteCase`）

- **宿主进程侧**（只链 `XTTestRemote`）：继承 `XTRemoteCase`，实现 `+remoteIdentifier`（加 `xttest.` 前缀后总长 `< 128` 字节）与 `-test`，反射自动注册为全局 Conduit 服务。
- **CLI 侧**：在 `spec.requirements` 写 `XTRequireApp(...)` / `XTRequireDeb(...)`，在 CLI `-setUp` 拉起宿主 App，在 `spec.remoteIdentifier` 填同一个 ID 即可（不重写 `-test` 时自动执行四阶段 Conduit 探测 → `setUp` → `test` → `tearDown`，崩溃自动附 `.ips`）。

## 3. 常用命令速查

```bash
<cmd> test                         # 跑全部用例（默认 pytest 点阵输出）
<cmd> test -v                      # 逐条输出 PASS/FAIL/SKIP、耗时与简介
<cmd> test --json                  # NDJSON 流式事件（含 duration 与整数 duration_ms）
<cmd> test -k 'trace*'             # 跨模块按 glob / 子串 / #tag 筛选
<cmd> test --repeat 5 -x           # 重复压测 5 轮，遇到首条失败立即中止
<cmd> test <module> [c1,c2]        # 跑指定模块 / 指定用例
<cmd> test ... --skip <case>       # 排除指定用例（可多次指定）
<cmd> test list                    # 按模块树列出用例与依赖
<cmd> test info <module> <case>    # 查看单条用例完整规格文档
<cmd> test check                   # 静态体检（全过 0，有错 100）
<cmd> test exportcache             # 输出 tests[] 缓存 JSON
```

## 4. 细项参考（按需读取）

- [references/assert.md](references/assert.md)：`XTAssert*` 全家桶、异步 `XTTestExpectation` / `XTWaiter`、`XTSkip*` / `XTWarn` / `XTExpectFailure`
- [references/lifecycle.md](references/lifecycle.md)：完整生命周期执行顺序、模块嵌套、作用域合并、依赖预检（`requirements`）与 `caseId` 推导规则
- [references/cli.md](references/cli.md)：CLI 全部子命令/参数、NDJSON 事件格式、零胶水与手动挂载接口（`XTTestCommand`）
