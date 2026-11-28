---
name: xttest
description: XTTest 与 XTTestRemote——越狱设备端测试框架（对齐 XCTest 心智，CLI 侧强依赖 XTCommand 自动挂载 test 命令族与 --xt-describe tests[]，Tweak 侧仅链 XTTestRemote + Conduit 跑进程内远程用例）。写设备端单元测试、模块基类嵌套、XTTestSpec 必填元数据、requires 环境依赖、XTAssert*/XTTestExpectation 异步等待、或 Tweak XTRemoteCase 进程内测试时使用。
---

# XTTest / XTTestRemote

越狱设备端测试框架，分两个动态库：
- **`XTTest.framework`**（CLI 侧，强依赖 `XTCommand` + `XTTestRemote`）：`#import <XTTest/XTTest.h>`，Other Linker Flags 加 `-framework XTTest`；`XTHEOS_PACKAGE_DEPENDS` 加 `com.summer.xttest`。
- **`XTTestRemote.framework`**（Tweak 侧，仅依赖 `Conduit`）：`#import <XTTestRemote/XTTestRemote.h>`，Other Linker Flags 加 `-framework XTTestRemote`；`XTHEOS_PACKAGE_DEPENDS` 加 `com.summer.xttest-remote`。

## 1. CLI 侧写法（一类一用例 + 零胶水自动挂载）

不需要在 `main()` 里写任何测试注册代码：只要链接 `XTTest` 并编入至少 1 个 `XTTestCase` 子类，`XTCommandMain` 会自动挂出 `test` 子命令（空根纯测试 CLI 自动挂根）并把 `tests[]` 导出进 `--xt-describe`。没有测试用例时 `test` 完全不显示。

```objc
#import <XTTest/XTTest.h>

@interface AwemeModule : XTTestCase @end
@implementation AwemeModule
+ (void)configureModule:(XTModuleSpec *)module {
    module.name    = @"aweme";        // 必填
    module.summary = @"抖音功能测试";  // 必填（缺报定义错误 100）
}
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;   // 操作类模块推荐设 NO（默认 YES）
}
@end

@interface AwemeParseFeedTest : AwemeModule @end
@implementation AwemeParseFeedTest
- (void)configure:(XTTestSpec *)spec {
    // 4 个必填（缺任一 → test check / --xt-describe 退出码 100）
    spec.summary  = @"解析首页 Feed";
    spec.purpose  = @"验证模型反序列化";
    spec.approach = @"喂入样例 JSON → 解析 → 校验字段";
    spec.expect   = @"返回非空且字段一致";
    // 注意：OC 属性名为 requirements（避开 C++20 关键字 requires）；JSON 导出键为 "requires"
    spec.requirements = @[ XTRequireFile(@"/var/mobile/Library/Caches/sample.json") ];
}
- (void)test {
    XTAssertTrue(YES);
}
@end
```

## 2. Tweak 进程内远程测试（`XTRemoteCase`）

- **Tweak 侧**（只链 `XTTestRemote`，不沾 `XTCommand`）：继承 `XTRemoteCase`，实现 `+remoteIdentifier`（加 `xttest.` 前缀后总长 `< 128` 字节）与 `-test`，反射自动注册为全局 Conduit 服务。
- **CLI 侧**：在 `spec.requirements` 写 `XTRequireApp(...)` / `XTRequireDeb(...)`，在 CLI `-setUp` 拉起宿主 App，在 `spec.remoteIdentifier` 填同一个 ID 即可（不重写 `-test` 时自动执行四阶段 Conduit 探测 → `setUp` → `test` → `tearDown`，崩溃自动附 `.ips`）。

## 3. 常用命令

```bash
<cmd> test                         # 跑全部用例
<cmd> test list                    # 按模块树列出用例与依赖
<cmd> test info <module> <case>    # 查看单条用例完整规格文档
<cmd> test <module> [c1,c2]        # 跑指定模块 / 指定用例
<cmd> test ... --skip <case>       # 排除用例
<cmd> test check                   # 静态体检（全过 0，有错 100）
<cmd> test exportcache             # 输出 tests[] 缓存 JSON
```
