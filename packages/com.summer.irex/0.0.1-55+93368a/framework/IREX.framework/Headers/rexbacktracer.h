/*
 * Rex — 逆向底座库(纯 C)
 * rexbacktracer.h —— 线程调用栈回溯(多引擎)。对标 frida-gum gumbacktracer 扩「多引擎 + 多线程」:
 * 回溯产返回地址链;符号化 = 逐帧过 rex_symbol(回溯与符号解耦)。
 *
 * 两拨接口:
 *   便利 —— rex_thread_backtrace(tid) / rex_thread_backtrace_symbols(tid):默认引擎、tid=0 表当前线程、
 *     返回值由线程局部缓冲持有(复用、不用 free)。90% 场景用它,一行拿地址或可读符号栈。
 *   自定义 —— 取对应引擎的回溯器单例(无配置故单例、不用 free),按目标来源调 generate_thread(tid)
 *     或 generate_context(cpu_context) 出原始帧(返 rbool 是否成功);再自行逐帧 rex_symbol_from_address 差符号。
 *
 * 维度分清:① 回溯器能力 —— 任意线程(accurate/fuzzy/fp)/ 仅当前线程(nsthread);② 目标来源参数 ——
 * tid(0=当前)或现场寄存器 cpu_context;③ 返回 —— rbool 是否成功 + frames。能力不支持的组合明确返 false。
 *
 * 引擎多态(rex-c-style 对象模型:backtracer 手写 vtable),每引擎一个单例、不用枚举:
 *   accurate —— 精确 unwind(compact-unwind/fp);无假帧,遇无 fp 帧截断。
 *   fuzzy    —— 扫栈猜;不截断,可能含假帧。
 *   fp       —— fp 链;alloc-safe(纯读栈,可在 malloc hook / 挂起线程用)。
 *   nsthread —— Foundation callStackReturnAddresses;仅当前线程。
 * 引擎与后端解耦(便于日后替换实现);工厂不可用时返 NULL。第三方藏在 backend。cpu_context 复用 RexCpuContext。
 * 全线程回溯 = 013 rex_process_enumerate_threads 拿各 tid 逐个调本模块(不另造枚举)。
 */
#ifndef REX_BACKTRACER_H
#define REX_BACKTRACER_H

#include <IREX/rexdefs.h>
#include <IREX/rexprocess.h>   /* RexThreadId */

#ifdef __cplusplus
extern "C" {
#endif

#define REX_MAX_BACKTRACE_DEPTH 128

/* —— typedef 区域 —— */

typedef struct _RexBacktracer RexBacktracer;   /* 不透明回溯器句柄(按引擎多态) */
typedef struct _RexBacktrace RexBacktrace;     /* 回溯结果值容器 */

/* —— 回溯结果(值容器,栈上传,无所有权;超 REX_MAX_BACKTRACE_DEPTH 截断) —— */

struct _RexBacktrace
{
  ruint32 len;
  RexAddress frames[REX_MAX_BACKTRACE_DEPTH];
};

/* —— 便利(免对象、默认引擎;tid=0 表当前线程;返回值线程局部复用,不用 free) —— */

/* 原始返回地址链。返回值仅在本线程下次调用便利函数前有效,要留存请自拷贝。 */
REX_API const RexBacktrace *rex_thread_backtrace(RexThreadId tid);
/* 符号化字符串数组(每帧一串,NULL 结尾),等价 [NSThread callStackSymbols]。内存语义同上。 */
REX_API const rchar *const *rex_thread_backtrace_symbols(RexThreadId tid);

/* —— 自定义:回溯器单例(两类能力,见注;不归调用方 free;不可用返 NULL) —— */

REX_API const RexBacktracer *rex_backtracer_obtain_accurate(void);   /* 任意线程 */
REX_API const RexBacktracer *rex_backtracer_obtain_fuzzy(void);      /* 任意线程 */
REX_API const RexBacktracer *rex_backtracer_obtain_fp(void);         /* 任意线程;alloc-safe */
REX_API const RexBacktracer *rex_backtracer_obtain_nsthread(void);   /* 仅当前线程 */

/*
 * 回溯:返 rbool 是否成功(能力不支持的组合明确返 false,不静默造假)、成功时填 output。
 * 按目标来源二选一 —— tid(tid=0 表当前线程)或现场寄存器 cpu_context(异常/hook 现场)。
 * 仅当前线程的回溯器(nsthread):generate_thread 只对当前线程成功、generate_context 返 false。
 */
REX_API rbool rex_backtracer_generate_thread(const RexBacktracer *self, RexThreadId tid, REX_OUT RexBacktrace *output);
REX_API rbool rex_backtracer_generate_context(const RexBacktracer *self, const RexCpuContext *cpu_context, REX_OUT RexBacktrace *output);

#ifdef __cplusplus
}
#endif

#endif // REX_BACKTRACER_H
