# vendor: dyld `mach_o` 只读解析子集

`rex_macho`(011)的解析引擎。从 Apple 开源 dyld vendor 进来的 **Mach-O 只读解析**子集,
经 `rexmacho.mm` 的 extern "C" 门面包成纯 C / block 的 `rex_macho_*` API。

## 出处

- 仓库:<https://github.com/apple-oss-distributions/dyld>
- Commit:`fd8d0c4d52320ebf64db34f3cb280310d905c5ae`(2026-06-15)
- 目录:`mach_o/`(读解析库)· `common/`(容器/字符串辅助)· `lsl/`(low-level 支撑:Allocator 等)

## 子集范围(读,绕开 Image)

只取 `UnsafeHeader`(Header)+ `NListSymbolTable` / `ExportsTrie` / `FunctionStarts` / `ObjC`
及其闭包(Architecture/Platform/Version/Policy/Symbol/Error/MachODefines + common/lsl 辅助),
共 **35 文件 / ~12.7k 行**,自包含。**刻意不取** `Image.h`(组合器,会拉入 fixup/bind/rebase 等注入原料)
与 `mach_o_writer/`(写侧,rex 只读)。

## 改动声明(宪章 VII / XIV)

- **未改动 dyld 源**。如需改动(补构建桩/宏),必须在本 README 逐条记录 patch,不得静默改。
- 编译隔离:整个 vendor 目标以 `-fvisibility=hidden` + `-fno-exceptions -fno-rtti` 编译;
  符号经 prelink-localize + `rex.exp` 白名单屏蔽,对外只暴露 `rex_macho_*`(宪章 III)。

## 构建 spike 结论(T003,2026-07-20)

**核心解析器编过 ✅**(iOS arm64,`-std=c++20 -fno-exceptions -fno-rtti`):
Architecture · Platform · Policy · Version32/64 · Symbol · NListSymbolTable · ObjC ·
FunctionStarts · GradedArchitectures · LoggingStub · TargetPolicy —— **12 个,dyld 解析逻辑本身在公开 SDK 下可编**。

**卡点集中在 dyld 的 `lsl` 支撑库(内存 substrate),非解析逻辑**:

| 卡点 | 文件 | 性质 |
|---|---|---|
| `<mach/mach_vm.h>` 第一行 `#error unsupported` | lsl/Allocator.cpp | **硬墙**:公开 iOS SDK 不给 mach_vm,无宏可绕 |
| `<CrashReporterClient.h>` 缺 | lsl/Allocator.h | 私有头,可空 shim |
| `<_simple.h>` 缺 + shim typedef 撞名 | Error.cpp / Allocator.h | 私有头,shim 待修 |
| `<mach-o/dyld_introspection.h>` 缺 | Misc.cpp | Misc.cpp introspection 部分,读子集或不需要 |

**根因**:dyld 的 `lsl::Allocator` 是真·基于 `mach_vm_map` 的 VM 分配器,假设"自己就是 loader"。
mach_o 的容器(Vector/BTree)线程了 Allocator → 核心解析间接依赖它。

**已建 shim**:`shims/_simple.h`(待修 typedef)· `shims/System/sys/csr.h`(空,无符号被用)。
**已排除**:Archive/Universal(`.a`/fat,单镜像 lookup 不需要,拖 `ar.h`)。

### ✅ 最终结论(路 A 成功):**19 个 .cpp 全部编过**,dyld 源零改动

iOS arm64 + `-std=c++20 -fno-exceptions -fno-rtti -fvisibility=hidden` 下全部编译通过。
关键:mach_vm/CrashReporter/_simple/DyldRuntimeState 等私有依赖**全部只是 include、未用符号或运行时存在**,
用 shim 头补声明即可,**不动 dyld 源**。恢复了 Universal/Archive(Misc.cpp 的 forEachHeader 用),shim 了 ar.h。

## shims/ 清单(补 SDK 缺的私有头,不改 dyld 源;宪章 VII)

| shim | 补什么 | 为何安全 |
|---|---|---|
| `_simple.h` | `_simple_*`(libsystem 私有) | 运行时存在;dyld 以 void* 持句柄,参数用 void* |
| `System/sys/csr.h` | 空 | 被 include,无符号使用 |
| `CrashReporterClient.h` | `CRSetCrashLogMessage` 空宏 | 仅崩溃日志,空实现 |
| `mach/mach_vm.h` | `mach_vm_map` 等声明 | 运行时存在(libsystem),仅头被 SDK #error 挡 |
| `mach-o/dyld_introspection.h` · `mach-o/dyld_priv.h` | 空 | Misc.cpp 仅 include,无符号使用 |
| `DyldRuntimeState.h` | 空 | Allocator.cpp 仅 include(实际用在 BUILDING_DYLD 门内),无符号使用 |
| `ar.h` | 标准 Unix 归档定义 | SDK 缺;标准内容 |
| `os/lock.h` | `#include_next` + `os_unfair_lock_lock_with_options` 声明 | 私有 API,运行时存在 |
| `Image.h` | 空 | fixup 解码器(ChainedFixups/BindOpcodes/RebaseOpcodes.cpp)仅 include,正文不用 Image 类 |

> ✅ **已验(真机 d4)**:上述"运行时存在"的私有函数(_simple_* 等)在越狱 iOS 链接 libSystem 正常解析,
> test_rexmacho 正常跑完(见 011 Phase C/D 真机测试)。

## rex 自有补洞(非 dyld 源)

- `shims/rex_chainedfixups_writer_stub.cpp`:本快照 `ChainedFixups.h` 把基类 `PointerFormat::writeChainEntry`
  声明为非纯虚但 .cpp 未提供本体(reader/writer 版本错配),基类 vtable 因 key function `ptrAlignmentSize`
  有本体而被发射 → 引用缺失符号。rex 只用**读**路径,补一个不被调用的定义满足链接。**dyld 源零改动**。

## T019 追加 vendor(fixup 解码器)

Fixups · ChainedFixups · BindOpcodes · RebaseOpcodes(各 .h/.cpp)—— 供 `enumerate_fixups` 走
未 fixup 镜像的 rebase 链 + bind 导入。`mach-o/fixup-chains.h` SDK 自带;`MappedSegment` 由头自带。

## patch 记录

（dyld 源**零改动**。所有适配走 shims/ 外挂头 + rex 自有补洞 TU。若日后必须改 vendor 源,在此逐条记:文件·行·原因。）
