# 动态 Trace 二进制录制器（`rextracerecorder.h`）

`#include <IREX/rextracerecorder.h>` 挂接在 `RexTraceSession` 上，将事件流、全量镜像/段表、懒追加静态字典、寄存器 Keyframe+Delta、内存归属（`rex_memory_lookup`）与两层参数/返回值采样通过多块缓冲池 + 后台写线程异步落盘为 `.rextrace` v1 二进制文件。

---

## 1. 创建、挂接与释放

```c
const rchar      *rex_trace_recorder_get_error(void);
RexTraceRecorder *rex_trace_recorder_new(RexTraceSession *session,
                      const RexTraceRecorderOptions *options);
void              rex_trace_recorder_free(RexTraceRecorder *recorder);
```

- `rex_trace_recorder_new` 自动在 `session` 上注册事件回调（`options->events == 0` 默认订阅 `REX_TRACE_EVENT_ALL`，否则自动并入 `BEGIN | END`）。
- 启动/停止仍直接通过 `RexTraceSession`（Stalker `follow_current`/`unfollow` 或 QBDI `call`/`run`）控制。
- 收到 `REX_TRACE_EVENT_END` 时自动写出 `REC_SUMMARY`、`REC_INDEX`（Keyframe 跳表）与 32 字节 File Footer，并刷盘触发 `finished = true` 的进度回调。

---

## 2. 精准签名表、业务锚点与进度回调

```c
/* 注册/覆盖 C 函数精准序列化签名（"<ret>:<args>"，如 strlen="Q:s", memcpy="p:B2b2Q"） */
rbool rex_trace_recorder_add_signature(RexTraceRecorder *recorder,
          const rchar *symbol_name, const rchar *encoding);

/* 随时写入带当前步号 seq 的业务锚点（如明文/密文/断点标记） */
rbool rex_trace_recorder_mark(RexTraceRecorder *recorder,
          const rchar *tag, rconstpointer data, rsize size);

rbool rex_trace_recorder_flush(RexTraceRecorder *recorder);
rbool rex_trace_recorder_get_stats(const RexTraceRecorder *recorder,
          REX_OUT RexTraceRecorderStats *output);
```

- **两层采样策略**：命中签名表（内置 `strlen`/`strcmp`/`memcpy`/`memmove`/`memset`/`malloc`/`free` 等 + 自定义注册）按签名精准采样；未知函数自动兜底采样 `X0..X8`（`BEFORE`）与 `X0, X1`（`RESUME`）中指向可读数据的指针。
- **进度回调**：在后台写线程按 `progress_interval_ms`（默认 `1000ms`）汇报 `elapsed_ns`、`total_steps`、`bytes_written`、`steps_per_sec`、`bytes_per_sec` 与 `finished`。
