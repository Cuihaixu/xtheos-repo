# 进程、线程、内存区与硬件断点（`rexprocess.h`）

`#include <IREX/rexprocess.h>` 提供本进程（`mach_task_self`）的身份查询、线程枚举与控制、线程 `errno`、VM/堆区间枚举、模块便利门面，以及 ARM64 硬件断点/观察点。

---

## 1. 进程身份与线程 errno

```c
RexProcessId rex_process_get_id(void);
RexThreadId  rex_process_get_current_thread_id(void);
rbool        rex_process_is_debugger_attached(void);
RexOsKind    rex_process_get_native_os(void);

/* 保存/恢复当前线程 errno（hook 回调内保护调用方错误码） */
rint32       rex_process_get_system_error(void);
void         rex_process_set_system_error(rint32 value);
```

---

## 2. 线程枚举与控制

```c
void  rex_process_enumerate_threads(RexThreadLookupMask mask, RexFoundThreadFunc func, rpointer user_data);
rbool rex_process_has_thread(RexThreadId thread_id);

/* 目标线程控制：严禁传当前线程 id（返回 false 防自死锁） */
rbool rex_process_modify_thread(RexThreadId thread_id, RexModifyThreadFunc func, rpointer user_data);
rbool rex_process_suspend_thread(RexThreadId thread_id);
rbool rex_process_resume_thread(RexThreadId thread_id);
```

### `RexThreadLookupMask`（按需解维）

- `REX_THREAD_LOOKUP_STATE` / `NAME` / `CPU_CONTEXT` / `ENTRYPOINT` / `STACK_RANGE`
- 组合宏：`REX_THREAD_LOOKUP_FULL`
- 回调内 `details->mask` 表示实际解出的维；`details->name` 为借用串，仅回调内有效。

---

## 3. VM / Malloc 内存区枚举与模块便利门面

```c
/* 不依赖 rex_memory_lookup 监控布防 */
void rex_process_enumerate_ranges(RexPageProtection prot, RexFoundProcessRangeFunc func, rpointer user_data);
void rex_process_enumerate_malloc_ranges(RexFoundMallocRangeFunc func, rpointer user_data);

/* 薄转调 rex_module_map_obtain() 全局图，返回的 RexModule * 勿 free */
RexModule *rex_process_get_main_module(void);
RexModule *rex_process_find_module_by_name(const rchar *name);
RexModule *rex_process_find_module_by_address(RexAddress address);
rbool      rex_process_find_function_range(RexAddress address, REX_OUT RexMemoryRange *output);
void       rex_process_enumerate_modules(RexFoundModuleFunc func, rpointer user_data);
```

---

## 4. ARM64 硬件断点与观察点

- 硬件槽位有限（通常 ~6 个执行断点 + ~4 个观察点），槽位耗尽或缺少 debugger entitlement 时返回 `false` 不崩。
- `conditions`：`REX_WATCH_READ` / `REX_WATCH_WRITE`（可按位或）。
- **两套派发模式**：
  - **纯 C 版**：命中走 `rex_exceptor` 通用 handler（收 `RexExceptionDetails`，`type = BREAKPOINT / SINGLE_STEP`）。
  - **Block 版（`_b` 后缀，推荐）**：命中直接回调所绑 `RexBreakpointBlock`，收到 `RexBreakpoint *bp`（`bp->context` **可写，改了回写生效**；观察点命中时 `bp->access_address` 与 `bp->access_op` 有效）。

```c
rbool rex_process_set_hardware_breakpoint(RexThreadId tid, ruint32 slot, RexAddress address);
rbool rex_process_unset_hardware_breakpoint(RexThreadId tid, ruint32 slot);
rbool rex_process_set_hardware_watchpoint(RexThreadId tid, ruint32 slot, RexAddress address, rsize size, RexWatchConditions conditions);
rbool rex_process_unset_hardware_watchpoint(RexThreadId tid, ruint32 slot);

/* iOS Block 版（__BLOCKS__ 且未定义 REX_NO_BLOCKS） */
rbool rex_process_set_hardware_breakpoint_b(RexThreadId tid, ruint32 slot, RexAddress address, RexBreakpointBlock block);
rbool rex_process_set_hardware_watchpoint_b(RexThreadId tid, ruint32 slot, RexAddress address, rsize size, RexWatchConditions conditions, RexBreakpointBlock block);
```
