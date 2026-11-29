# 动态 Trace 会话：Stalker / QBDI 双引擎（`rextrace.h`）

`#include <IREX/rextrace.h>` 提供统一的 ARM64 / ARM64e 动态指令与事件跟踪底座，支持 **Frida Stalker**（`REX_TRACE_ENGINE_STALKER`）与 **QBDI**（`REX_TRACE_ENGINE_QBDI`，双架构 fat `arm64 + arm64e`），消费者只需写一套回调即可无缝切换引擎。

---

## 1. 会话生命周期与错误

```c
const rchar *rex_trace_get_error(void); /* 线程局部最近错误串，勿 free */

RexTraceSession *rex_trace_session_new(RexTraceEngine engine);
/* 非阻塞释放所有权：func 可为 NULL；非 NULL 时在后台清理完成后通知一次。
 * 严禁在 RUNNING 且未请求 unfollow / 同步执行中释放！ */
void rex_trace_session_free(RexTraceSession *session, RexTraceReleasedFunc func, rpointer user_data);

RexTraceEngine     rex_trace_session_get_engine(const RexTraceSession *session);
RexStalkerSession *rex_trace_session_as_stalker(RexTraceSession *session); /* 非 Stalker 返 NULL */
RexQbdiSession    *rex_trace_session_as_qbdi(RexTraceSession *session);    /* 非 QBDI 返 NULL */

RexTraceState      rex_trace_session_get_state(const RexTraceSession *session);       /* INITIALIZED / RUNNING / STOPPING / STOPPED */
RexTraceStopReason rex_trace_session_get_stop_reason(const RexTraceSession *session); /* NONE / COMPLETED / REQUESTED / SAFETY_LIMIT / ERROR */
```

---

## 2. 关注范围与排除范围（必须在 `INITIALIZED` / `STOPPED` 配置）

默认**无范围时不隐式跟踪全部代码**，启动前必须至少添加一个关注范围（否则返 `REX_TRACE_CODE_NO_RANGES`）：

```c
rbool rex_trace_session_follow_module(RexTraceSession *session, RexModule *module);
rbool rex_trace_session_follow_range(RexTraceSession *session, const RexMemoryRange *range);
rbool rex_trace_session_exclude(RexTraceSession *session, const RexMemoryRange *range);
rbool rex_trace_session_clear_all_ranges(RexTraceSession *session);
rbool rex_trace_session_enumerate_followed(RexTraceSession *session, RexTraceRangeFunc func, rpointer user_data);
```

---

## 3. 事件订阅（全部 14 类，`REX_TRACE_EVENT_ALL`）

```c
RexTraceEventMask rex_trace_session_get_supported_events(const RexTraceSession *session);
RexTraceEventMask rex_trace_session_get_events(const RexTraceSession *session);
rbool rex_trace_session_set_event_callback(RexTraceSession *session,
    RexTraceEventMask events, RexTraceEventFunc func, rpointer user_data);
```

| 事件位 | 阶段（`context->phase`） | 载荷访问 | 说明 |
|---|---|---|---|
| `REX_TRACE_EVENT_INSTRUCTION` | `BEFORE` | 仅 `ev->type` + `context->insn` | 静态缓存反汇编/opcode/操作数/寄存器读写位图；`context->prev_insn` / `prev_cpu_context` 提供上一条现场 |
| `REX_TRACE_EVENT_BLOCK_BEGIN` / `BLOCK_END` | `BEFORE` | `ev->block` | `block_id`、`previous_block_id`（有 gap 为 0）、`[start, end)`；`BLOCK_END` 在终止指令执行前投递 |
| `REX_TRACE_EVENT_CALL` | `BEFORE` / `RESUME` / `INCOMPLETE` | `ev->call` | 含 `BL/BLR` 与跨函数尾调用 `B/BR`；唯一 `call_id`、`parent_call_id`、`depth`、`kind`（`INTERNAL`/`STUB`/`UNKNOWN`）、缓存的 `target_lookup`、`before_context` / `after_context` |
| `REX_TRACE_EVENT_FUNCTION` | `RESUME` / `BEFORE` | `ev->function` | 函数范围切换，`previous` / `current` 及缓存的 `RexModuleLookup *` |
| `REX_TRACE_EVENT_MEMORY_READ` | `BEFORE` | `ev->memory` | 最多 2 项（`LDP` 拆成 2 项），带 `address`/`size`/`before_value` |
| `REX_TRACE_EVENT_MEMORY_WRITE` | `AFTER` | `ev->memory` | 指令成功写完后只回调一次，同时带 `before_value` 与 `after_value` |
| `REX_TRACE_EVENT_MEMORY_ALLOC` | `RESUME` | `ev->memory_alloc` | `malloc/valloc/calloc/realloc/new/new[]` 成功返回非空时投递，带全局配对 `alloc_id`、`call_id`、`requested_size` |
| `REX_TRACE_EVENT_MEMORY_FREE` | `BEFORE`（`realloc` 旧块在 `RESUME`） | `ev->memory_free` | `free/delete/delete[]/realloc` 投递，自动按地址匹配原 `alloc_id` 与 `allocated_size`（`free(NULL)` 时为 0） |
| `REX_TRACE_EVENT_SVC_BEFORE` / `SVC_AFTER` | `BEFORE` / `AFTER` | `ev->svc` | 原始 `svc #imm` 立即数；`SVC_AFTER` 的 `prev_cpu_context` 保留进入 syscall 前寄存器（如 `x16`） |
| `REX_TRACE_EVENT_BEGIN` / `STOPPING` / `END` | `NONE` | 仅 `ev->type` | 生命周期通知，`pc = 0`、`cpu_context = NULL` |

**重要约定**：
- 同 PC、同阶段的多个命中事件合并在一次 `RexTraceEventContext` 回调中，**必须遍历 `context->events[0..event_count-1]`**，不要假设数组顺序。
- 所有 `cpu_context`、`events`、`before_value`/`after_value` 均为**只读借用指针**，仅在回调期间有效。

---

## 4. 引擎专属执行控制

### Stalker（适合挂接当前线程或目标线程）

```c
RexTraceCode rex_stalker_session_follow_current(RexStalkerSession *session);
RexTraceCode rex_stalker_session_follow_thread(RexStalkerSession *session, RexThreadId thread_id);
RexTraceCode rex_stalker_session_activate(RexStalkerSession *session, RexAddress target);
RexTraceCode rex_stalker_session_deactivate(RexStalkerSession *session);
rbool        rex_stalker_session_unfollow(RexStalkerSession *session);
```

### QBDI（适合同步隔离执行单个函数或地址区间）

```c
rbool        rex_qbdi_session_set_context(RexQbdiSession *session, const RexCpuContext *input);
rbool        rex_qbdi_session_get_context(const RexQbdiSession *session, REX_OUT RexCpuContext *output);
RexTraceCode rex_qbdi_session_run(RexQbdiSession *session, RexAddress start, RexAddress stop);
RexTraceCode rex_qbdi_session_call(RexQbdiSession *session, RexAddress function,
                 const ruint64 *arguments, ruint32 argument_count, REX_OUT ruint64 *return_value);
```

---

## 5. 统计与限流 / 多块循环熔断

### 运行统计（每次新运行自动清零，`END` 前冻结）

```c
RexTraceStats st = { 0 };
if (rex_trace_session_get_stats(session, &st)) {
  /* st.elapsed_ns, st.instruction_count, st.block_count, st.call_count,
   * st.incomplete_call_count, st.stub_call_count, st.function_transition_count,
   * st.memory_read_count/bytes, st.memory_write_count/bytes,
   * st.memory_alloc_count/allocated_bytes, st.memory_free_count,
   * st.svc_count, st.exclusive_region_count, st.coverage_gap_count,
   * st.stalker.{compiled_block_count, executed_block_count} / st.qbdi.cached_instruction_count */
}
```

### 安全阀与多块/跨方法工作集循环检测

```c
RexTraceLimits limits = {
  .max_instructions   = 0,     /* 0 = 不限 */
  .max_blocks         = 500000,
  .loop_window_blocks = 8192,  /* 0 = 关闭；最近 8192 块内去重地址 <= 32 触发 */
  .loop_max_distinct  = 32,    /* 1..64（0 时默认 32） */
};
/* func == NULL：命中直接熔断（stop_reason = REX_TRACE_STOP_SAFETY_LIMIT）；
 * func != NULL：回调返回 STOP 熔断，返回 CONTINUE 放行（循环窗口自动重置） */
rex_trace_session_set_limits(session, &limits, NULL, NULL);
```

---

## 6. 最小示例（QBDI 同步跟踪单函数）

```c
static void on_event(const RexTraceEventContext *ctx, rpointer ud) {
  for (ruint32 i = 0; i < ctx->event_count; i++) {
    const RexTraceEvent *ev = &ctx->events[i];
    if (ev->type == REX_TRACE_EVENT_CALL && ctx->phase == REX_TRACE_PHASE_BEFORE) {
      printf("CALL #%llu -> 0x%llx\n", ev->call.call_id, ev->call.target);
    }
  }
}

RexTraceSession *s = rex_trace_session_new(REX_TRACE_ENGINE_QBDI);
rex_trace_session_follow_module(s, rex_process_get_main_module());
rex_trace_session_set_event_callback(s, REX_TRACE_EVENT_CALL | REX_TRACE_EVENT_END, on_event, NULL);
ruint64 args[2] = { 10, 20 }, ret = 0;
rex_qbdi_session_call(rex_trace_session_as_qbdi(s), REX_ADDRESS(&my_func), args, 2, &ret);
rex_trace_session_free(s, NULL, NULL);
```
