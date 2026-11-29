---
name: irex
description: IREX——iOS 越狱纯 C 逆向底座动态库（Hook/插桩/补丁/重绑定、Mach-O 解析、模块图与三维地址 Lookup、任意地址归属判定、进程/线程/硬件断点、原生异常 Try/Catch、多引擎栈回溯、多引擎符号解析、Stalker/QBDI 双引擎动态 Trace）。当用户在 xtheos / iOS 逆向工程里使用 IREX（#include <IREX/IREX.h> 或任意 rex*.h），需要做 inline hook、符号重绑定、Mach-O 解析、地址归属判断、硬件断点、异常捕获、调用栈回溯、符号解析或动态 Trace 时用。按需读 references/ 下对应子文档：hook / platform / defs / macho / module / memory-lookup / process / exceptor / backtracer / symbol / trace。
---

# IREX

iOS 越狱环境下的**纯 C 逆向底座动态库**（支持 `arm64` + `arm64e`，覆盖 `rootful` / `rootless` / `roothide`），全部公开符号严格以 `rex_` 前缀导出，零第三方头泄漏。

- **伞头**：`#include <IREX/IREX.h>`（或在 `.m`/`.mm` 里 `#import <IREX/IREX.h>`），一次引入全部模块；也可按需单独 `#include <IREX/rextrace.h>` 等子头。

## 接入（xtheos 工程）

| 步骤 | 做法 |
|---|---|
| 链接 | Other Linker Flags 加 `-framework IREX`（SDK 壳在 `$(XTHEOS)/vendor/frameworks`） |
| deb 依赖 | `XTHEOS_PACKAGE_DEPENDS` 加 `com.summer.irex`（安装阶段自动检查依赖，避免运行时 `Library not loaded`） |
| 头文件 | `#include <IREX/IREX.h>`（纯 C / C++ / ObjC / ObjC++ 均可） |

## 先读这张表（常见先验在这里是错的）

| 你可能会这么写 | 在 IREX 里 | 后果 |
|---|---|---|
| `free()` 掉 `rex_module_map_obtain()` / `rex_exceptor_obtain()` / `rex_backtracer_obtain_*()` / `rex_symbolizer_obtain_*()` 返回的指针 | 这些都是**全局单例，严禁 free**；只对 `*_new` 返回的句柄调用 `*_free` | 进程崩溃或破坏全局单例 |
| 把 `RexDobbyRegisterContext` 和 `RexCpuContext` 直接强转互换 | 两者字段布局不同，不能强转 | 寄存器全部错位 |
| 在 `rex_process_modify_thread` / `suspend_thread` 里传当前线程 ID | 明确禁止操作当前线程，返回 `false` | 防止 `thread_suspend` 自死锁 |
| `rex_macho_find_segment` 拿到 `vmaddr` 直接当运行时指针解引用 | `RexMacho` 基类返回的是 **preferred（未加 slide）** 地址 | 缺 ASLR slide 必崩；运行态加 `rex_macho_image_get_slide` 或改用 `rex_module` |
| 用 `REX_MODULE_LOOKUP_FULL ^ REX_MODULE_LOOKUP_NAME` 排除某维 | 用位清除 `& ~REX_MODULE_LOOKUP_NAME` | 异或在位未置时会反向开启 |
| `rex_exceptor_try` 正常路径跑完不调 `rex_exceptor_catch` | 正常离开 `try` 块必须调 `rex_exceptor_catch(exc, &scope)` 弹出作用域 | 栈帧回收后下一次异常跳回悬空 `jmp_buf` 崩溃 |
| 不配置关注范围就直接启动 Trace（`follow_current` / `qbdi_call`） | 必须先 `follow_module` 或 `follow_range`，否则返回 `REX_TRACE_CODE_NO_RANGES` | 启动失败（默认不隐式跟踪全进程） |
| Trace 处于 `RUNNING` 且未 `unfollow` 时直接 `rex_trace_session_free` | 先 `unfollow`（或等同步 `qbdi_run/call` 返回）再 `free` | 触发调用违约断言 |
| 在 Trace 回调里只读 `context->events[0]` 或假设不同事件顺序固定 | 必须循环 `0..event_count-1` 按 `ev->type` 分派 | 漏掉合并在同一观察点的其他事件 |
| Trace 回调外直接保留 `context->cpu_context` / `events` / `before_value` 指针 | 全部为回调期只读借用数据，跨回调需自行拷贝 | 悬空指针读到脏数据 |
| 在 `dyld` `add_image` 回调内做 `RexMacho` 深解析 | 延后到查询时解析 | 持加载器锁重入死锁 |
| 把 `REX_STACK_LOOKUP_ROBUST_UNWIND` 传给 `rex_memory_lookup_stack` | 该位目前预留未实现，置位直接返回 `false` | 永远查不到栈归属 |

## 最小示例

```c
#include <IREX/IREX.h>
#include <stdio.h>

void demo_lookup_and_backtrace(RexAddress addr) {
  RexMemoryLookup ml = { 0 };
  if (rex_memory_lookup(addr, &ml)) {
    printf("addr=0x%llx kind=%d\n", addr, ml.kind);
  }
  const RexBacktrace *bt = rex_thread_backtrace(0);
  for (ruint32 i = 0; bt != NULL && i < bt->len; i++) {
    RexSymbol sym = { 0 };
    if (rex_symbol_from_address(bt->frames[i], &sym)) {
      rchar buf[512];
      rex_symbol_format(&sym, buf, sizeof(buf));
      printf("  #%u %s\n", i, buf);
    }
  }
}
```

## 按需读（`references/`，按头文件 1:1 覆盖）

| 场景 / 头文件 | 读 |
|---|---|
| `IREX.h` — 库版本、Dobby inline hook / instrument / code patch、fishhook 符号重绑定 | [references/hook.md](references/hook.md) |
| `rexplatform.h` — 平台/架构/位宽/OS/`REX_HAVE_PTRAUTH` 检测宏 | [references/platform.md](references/platform.md) |
| `rexdefs.h` — `r*` 标量类型、`RexMemoryRange`、`RexPageProtection`、`RexCpuContext` | [references/defs.md](references/defs.md) |
| `rexmacho.h` — Mach-O 内存态/文件态/fat/共享缓存解析、Accessor、ObjC/fixup/indirect | [references/macho.md](references/macho.md) |
| `rexmodule.h` — `RexModuleMap` / `RexModule`、三维地址 lookup、符号/导入/导出枚举 | [references/module.md](references/module.md) |
| `rexmemorylookup.h` — 栈→镜像→共享缓存→堆→VM 归属仲裁、开辟栈监控与统计 | [references/memory-lookup.md](references/memory-lookup.md) |
| `rexprocess.h` — 进程身份、线程枚举与控制、VM/malloc 区枚举、ARM64 硬件断点/观察点 | [references/process.md](references/process.md) |
| `rexexceptor.h` — 进程级异常/信号 handler、原生 `try/catch` 保护作用域 | [references/exceptor.md](references/exceptor.md) |
| `rexbacktracer.h` — `accurate`/`fuzzy`/`fp`/`nsthread` 多引擎调用栈回溯 | [references/backtracer.md](references/backtracer.md) |
| `rexsymbol.h` — `module`/`system` 双引擎地址符号化、名字/glob 搜索、`.dSYM` 加载 | [references/symbol.md](references/symbol.md) |
| `rextrace.h` — Stalker/QBDI 双引擎动态 Trace、14 类事件、统计与安全阀/循环熔断 | [references/trace.md](references/trace.md) |
| `rextracerecorder.h` — `.rextrace` v1 二进制录制器、异步块池落盘、两层参数采样与进度回调 | [references/trace-recorder.md](references/trace-recorder.md) |
