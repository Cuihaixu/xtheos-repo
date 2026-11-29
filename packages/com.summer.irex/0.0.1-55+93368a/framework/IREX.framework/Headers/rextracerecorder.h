/*
 * IREX — 动态 Trace 二进制录制与序列化器（.rextrace v1）。
 *
 * 挂接在 RexTraceSession 上，将事件流、全量镜像/段表、懒追加静态字典、
 * 寄存器 Keyframe+Delta、内存归属（rex_memory_lookup）及两层调用参数/返回值采样
 * 通过多块缓冲池 + 后台写线程异步落盘，并按周期汇报录制进度。
 */
#ifndef REX_TRACE_RECORDER_H
#define REX_TRACE_RECORDER_H

#include <IREX/rextrace.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _RexTraceRecorder RexTraceRecorder;
typedef struct _RexTraceRecorderProgress RexTraceRecorderProgress;
typedef struct _RexTraceRecorderOptions RexTraceRecorderOptions;
typedef struct _RexTraceRecorderStats RexTraceRecorderStats;

typedef void (*RexTraceProgressFunc)(const RexTraceRecorderProgress *progress, rpointer user_data);

struct _RexTraceRecorderProgress
{
  ruint64 elapsed_ns;
  ruint64 total_steps;
  ruint64 records_written;
  ruint64 bytes_written;
  ruint64 steps_per_sec;
  ruint64 bytes_per_sec;
  rbool finished;
};

struct _RexTraceRecorderOptions
{
  const rchar *output_path;           /* 输出 .rextrace 文件路径（必填） */
  RexTraceEventMask events;           /* 0 = 默认 REX_TRACE_EVENT_ALL */
  ruint32 keyframe_interval;          /* 0 = 默认 4096 步 */
  ruint32 chunk_size;                 /* 0 = 默认 1MB */
  ruint32 chunk_count;                /* 0 = 默认 4 块 */
  ruint32 init_stack_bytes;           /* 0 = 默认 16KB */
  ruint32 fallback_dump_bytes;        /* 0 = 默认 256B */
  ruint32 progress_interval_ms;       /* 0 = 默认 1000ms（仅配置 progress_func 时生效） */
  RexTraceProgressFunc progress_func; /* 可选：后台写线程定时进度回调 */
  rpointer progress_user_data;
  rbool disable_fallback_dump;
  rbool disable_memory_lookup;
  rbool disable_builtin_signatures;
};

struct _RexTraceRecorderStats
{
  ruint64 records_written;
  ruint64 bytes_written;
  ruint64 keyframes_written;
  ruint64 insn_dict_count;
  ruint64 symbol_dict_count;
  ruint64 region_dict_count;
  ruint64 io_flushes;
  ruint64 io_errors;
};

REX_API const rchar *rex_trace_recorder_get_error(void);

REX_API RexTraceRecorder *rex_trace_recorder_new(RexTraceSession *session,
    const RexTraceRecorderOptions *options);
REX_API void rex_trace_recorder_free(RexTraceRecorder *recorder);

/*
 * 注册/覆盖 C 函数精准序列化签名（类 ObjC type encoding）：
 *   格式 "<ret>:<arg0><arg1>..."
 *   类型码: v(void), i/q(signed 32/64), I/Q(unsigned 32/64), f/d(float/double),
 *           s(NUL 结尾 C 串), p(裸指针), @(ObjC id), :(SEL),
 *           b<k>(输入 buffer, 长度取第 k 个参数), B<k>(输出 buffer, RESUME 时按第 k 个参数长度采样)。
 * 示例: "Q:s"(strlen), "p:B2b2Q"(memcpy), "i:ss"(strcmp)。
 */
REX_API rbool rex_trace_recorder_add_signature(RexTraceRecorder *recorder,
    const rchar *symbol_name,
    const rchar *encoding);

REX_API rbool rex_trace_recorder_mark(RexTraceRecorder *recorder,
    const rchar *tag,
    rconstpointer data,
    rsize size);

REX_API rbool rex_trace_recorder_flush(RexTraceRecorder *recorder);

REX_API rbool rex_trace_recorder_get_stats(const RexTraceRecorder *recorder,
    REX_OUT RexTraceRecorderStats *output);

#ifdef __cplusplus
}
#endif

#endif /* REX_TRACE_RECORDER_H */
