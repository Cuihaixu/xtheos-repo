/*
 * Rex — 逆向底座库(纯 C)
 * rexprocess.h —— 进程/线程运行时能力层。对标 frida-gum `gumprocess`:进程身份 · 线程枚举/详情 ·
 * 线程控制(读写寄存器 / 暂停恢复)· 线程 errno · VM/堆区枚举 · 模块查询便利门面(转调 012)·
 * 硬件断点/观察点(写 debug 寄存器,015)。
 *
 * 只读 + 有限写(改目标线程寄存器 / 暂停恢复 / 上膛 debug 寄存器):操作本任务(mach_task_self)自身,不跨进程。
 * 硬件断点命中经 rex_exceptor 派发(见 rexexceptor.h);上膛跨线程需 debugger entitlement。
 */
#ifndef REX_PROCESS_H
#define REX_PROCESS_H

#include <IREX/rexdefs.h>
#include <IREX/rexmodule.h>   /* RexModule / RexModuleMap / RexFoundModuleFunc(模块门面转调 012) */

#ifdef __cplusplus
extern "C" {
#endif

/* —— typedef 区域 —— */

typedef ruint32 RexProcessId;                        /* 进程 id(pid) */

typedef ruint32 RexOsKind;                           /* 运行 OS(枚举,见下) */
typedef ruint32 RexThreadState;                      /* 线程状态(枚举,见下) */
typedef ruint32 RexThreadLookupMask;                 /* 线程详情按需解维掩码(手法对齐 007) */
typedef ruint32 RexMemoryOperation;                  /* 访存操作(读/写/执行,枚举见下;异常与观察点共用) */
typedef ruint32 RexWatchConditions;                  /* 观察点触发条件(读/写位,见下) */

typedef struct _RexThreadEntrypoint RexThreadEntrypoint;
typedef struct _RexThreadDetails RexThreadDetails;
typedef struct _RexFileMapping RexFileMapping;
typedef struct _RexProcessRangeDetails RexProcessRangeDetails;
typedef struct _RexMallocRangeDetails RexMallocRangeDetails;
typedef struct _RexBreakpoint RexBreakpoint;

typedef rbool (*RexFoundThreadFunc)(const RexThreadDetails *details, rpointer user_data);
typedef void (*RexModifyThreadFunc)(RexThreadId thread_id, RexCpuContext *cpu_context, rpointer user_data);
typedef rbool (*RexFoundProcessRangeFunc)(const RexProcessRangeDetails *details, rpointer user_data);
typedef rbool (*RexFoundMallocRangeFunc)(const RexMallocRangeDetails *details, rpointer user_data);

/* —— 枚举 —— */

enum {
  REX_OS_KIND_NONE    = 0,
  REX_OS_KIND_MACOS,
  REX_OS_KIND_IOS,
  REX_OS_KIND_TVOS,
  REX_OS_KIND_WATCHOS,
  REX_OS_KIND_LINUX,
  REX_OS_KIND_ANDROID,
  REX_OS_KIND_WINDOWS,
};

enum {
  REX_THREAD_STATE_RUNNING = 1,
  REX_THREAD_STATE_STOPPED,
  REX_THREAD_STATE_WAITING,
  REX_THREAD_STATE_UNINTERRUPTIBLE,
  REX_THREAD_STATE_HALTED,
};

/* 访存操作(值对齐 gum GumMemoryOperation)。 */
enum {
  REX_MEMORY_OP_INVALID = -1,
  REX_MEMORY_OP_READ    = 0,
  REX_MEMORY_OP_WRITE,
  REX_MEMORY_OP_EXECUTE,
};

/* 观察点触发条件(位,可或);READ|WRITE = 读写皆断。 */
enum {
  REX_WATCH_READ  = 1 << 0,
  REX_WATCH_WRITE = 1 << 1,
};

/*
 * 线程详情按需解维:位正交,未置的维不解算(省开销)。`enumerate_threads` 传入决定解哪几维;
 * `RexThreadDetails.mask` 回填实际解出的维。name/entrypoint 是 pthread 专有维,无 pthread 背景的
 * 线程该维置空(name=NULL)非缺陷。
 */
enum {
  REX_THREAD_LOOKUP_STATE       = 1 << 0,   /* 线程状态 */
  REX_THREAD_LOOKUP_NAME        = 1 << 1,   /* 线程名(pthread) */
  REX_THREAD_LOOKUP_CPU_CONTEXT = 1 << 2,   /* 寄存器现场 */
  REX_THREAD_LOOKUP_ENTRYPOINT  = 1 << 3,   /* 入口 routine + parameter(pthread) */
  REX_THREAD_LOOKUP_STACK_RANGE = 1 << 4,   /* 栈区间(base + size) */
};

#define REX_THREAD_LOOKUP_FULL                                              \
  (REX_THREAD_LOOKUP_STATE | REX_THREAD_LOOKUP_NAME |                       \
   REX_THREAD_LOOKUP_CPU_CONTEXT | REX_THREAD_LOOKUP_ENTRYPOINT |           \
   REX_THREAD_LOOKUP_STACK_RANGE)

/* —— 线程详情 —— */
/* RexCpuContext / RexVectorReg 在 rexdefs.h(中立地基,供 exceptor/调试器共用)。 */

struct _RexThreadEntrypoint
{
  RexAddress routine;
  RexAddress parameter;
};

/*
 * 借用串(name)与随详情结构仅**回调内有效**,要留存自行拷贝。`mask` 是实际解出的维,
 * 未解维的字段无意义(不要读)。
 */
struct _RexThreadDetails
{
  RexThreadLookupMask mask;
  RexThreadId id;
  const rchar *name;
  RexThreadState state;
  RexCpuContext cpu_context;
  RexThreadEntrypoint entrypoint;
  RexMemoryRange stack_range;
};

/* —— 内存区 —— */

/* path 为映射文件路径(匿名区为 NULL);offset/size 为文件内偏移与映射长度。 */
struct _RexFileMapping
{
  const rchar *path;
  ruint64 offset;
  rsize size;
};

/* file 为该区的文件映射(匿名区为 NULL)。 */
struct _RexProcessRangeDetails
{
  RexMemoryRange range;
  RexPageProtection protection;
  const RexFileMapping *file;
};

struct _RexMallocRangeDetails
{
  RexMemoryRange range;
};

/*
 * 硬件断点/观察点命中对象(断点域,非异常对象):命中时交给 block 的现场。
 * context 可改、改了回写生效(同 modify_thread)。access_address / access_op 仅**观察点**命中有意义
 * (命中的访存地址与读/写);执行断点时 access_address=0、access_op=REX_MEMORY_OP_INVALID。指针成员仅回调内有效。
 */
struct _RexBreakpoint
{
  RexThreadId thread_id;
  RexAddress address;
  RexCpuContext *context;
  RexAddress access_address;
  RexMemoryOperation access_op;
};

/* —— 进程身份 —— */

REX_API RexProcessId rex_process_get_id(void);
REX_API RexThreadId rex_process_get_current_thread_id(void);
REX_API rbool rex_process_is_debugger_attached(void);
REX_API RexOsKind rex_process_get_native_os(void);

/* —— 线程枚举 / 详情 —— */

REX_API void rex_process_enumerate_threads(RexThreadLookupMask mask, RexFoundThreadFunc func, rpointer user_data);
REX_API rbool rex_process_has_thread(RexThreadId thread_id);

/* —— 线程控制(作用于目标线程;传当前线程 id 返失败,防 thread_suspend 自死锁) —— */

REX_API rbool rex_process_modify_thread(RexThreadId thread_id, RexModifyThreadFunc func, rpointer user_data);
REX_API rbool rex_process_suspend_thread(RexThreadId thread_id);
REX_API rbool rex_process_resume_thread(RexThreadId thread_id);

/* —— 线程 errno(当前线程;供 hook 存/恢复调用方错误码) —— */

REX_API rint32 rex_process_get_system_error(void);
REX_API void rex_process_set_system_error(rint32 value);

/* —— 内存区枚举(自实现;不依赖 006/009 监控布防) —— */

REX_API void rex_process_enumerate_ranges(RexPageProtection prot, RexFoundProcessRangeFunc func, rpointer user_data);
REX_API void rex_process_enumerate_malloc_ranges(RexFoundMallocRangeFunc func, rpointer user_data);

/*
 * —— 硬件断点/观察点(015;写 arm64 debug 寄存器)——
 * slot 受硬件限(约 6 断点 + 4 观察点),用尽 / 无 debugger entitlement 返 false 不崩。
 * 上膛后命中经 rex_exceptor 派发:纯 C 版走通用异常 handler(收 RexExceptionDetails,type=BREAKPOINT/SINGLE_STEP);
 * block 版(下方 _b)命中直接进所绑 block、收 RexBreakpoint。
 */

REX_API rbool rex_process_set_hardware_breakpoint(RexThreadId thread_id, ruint32 slot, RexAddress address);
REX_API rbool rex_process_unset_hardware_breakpoint(RexThreadId thread_id, ruint32 slot);
REX_API rbool rex_process_set_hardware_watchpoint(RexThreadId thread_id, ruint32 slot, RexAddress address, rsize size, RexWatchConditions conditions);
REX_API rbool rex_process_unset_hardware_watchpoint(RexThreadId thread_id, ruint32 slot);

/* —— 模块查询便利门面(薄转调 012 全局图;012 仍是唯一真相源) —— */

REX_API RexModule *rex_process_get_main_module(void);
REX_API RexModule *rex_process_find_module_by_name(const rchar *name);
REX_API RexModule *rex_process_find_module_by_address(RexAddress address);
REX_API rbool rex_process_find_function_range(RexAddress address, REX_OUT RexMemoryRange *output);
REX_API void rex_process_enumerate_modules(RexFoundModuleFunc func, rpointer user_data);

/* —— iOS block 便利:下断点/观察点直接绑 block,命中进 block 收 RexBreakpoint —— */

#if REX_OS_DARWIN && defined(__BLOCKS__) && !defined(REX_NO_BLOCKS)
typedef void (^RexBreakpointBlock)(RexBreakpoint *bp);

REX_API rbool rex_process_set_hardware_breakpoint_b(RexThreadId thread_id, ruint32 slot, RexAddress address, RexBreakpointBlock block);
REX_API rbool rex_process_set_hardware_watchpoint_b(RexThreadId thread_id, ruint32 slot, RexAddress address, rsize size, RexWatchConditions conditions, RexBreakpointBlock block);
#endif

#ifdef __cplusplus
}
#endif

#endif // REX_PROCESS_H
