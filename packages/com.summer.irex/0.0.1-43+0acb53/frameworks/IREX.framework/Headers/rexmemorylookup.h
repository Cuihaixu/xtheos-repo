/*
 * Rex — 内存 lookup(地址归属)公开 C API。
 * rex_memory_lookup 按 栈 → 镜像 → 共享缓存 → 堆 → VM 顺序仲裁,返回最先命中的归属;各类也可单独查。
 * 监控默认懒装:首次 lookup 自动布防(只记范围);要开辟栈或存量块,提前调 *_monitor_enable。
 */
#ifndef REX_MEMORY_LOOKUP_H
#define REX_MEMORY_LOOKUP_H

#include <IREX/rexdefs.h>
#include <IREX/rexmodule.h>      /* 镜像命中复用 RexModuleLookup(镜像详情唯一真相源) */

#ifdef __cplusplus
extern "C" {
#endif

#define REX_MEMORY_BACKTRACE_MAX 40

/* 开辟栈里出现此帧 = 该块是监控启动前就存在的老块,开辟栈不可知(非规范地址,不会与真帧撞)。 */
#define REX_MEMORY_STACK_FRAME_PREENABLE  0xFFFFFFFF00000000ull

/* 回溯栈里出现此帧 = 该处确实有一帧,但其 fp/返回地址被混淆、解不出来(非规范地址,不会与真帧撞)。
 * 只在置了 REX_STACK_LOOKUP_ROBUST_UNWIND 时可能出现 —— 值得重点看:有人特意保护了它。 */
#define REX_MEMORY_STACK_FRAME_OBFUSCATED 0xFFFFFFFF00000001ull

/* 值即仲裁顺序:小者先判,先命中即返回。 */
typedef enum {
  REX_MEMORY_KIND_UNKNOWN      = 0,
  REX_MEMORY_KIND_STACK        = 1,   /* 线程栈 */
  REX_MEMORY_KIND_IMAGE        = 2,   /* 已加载镜像的某段 */
  REX_MEMORY_KIND_SHARED_CACHE = 3,   /* dyld 共享缓存内不属任何单模块段(如合并 __LINKEDIT) */
  REX_MEMORY_KIND_HEAP         = 4,   /* malloc 小堆块 */
  REX_MEMORY_KIND_VM           = 5,   /* vm_allocate / mmap 页级映射,兜底 */
} RexMemoryKind;

/* 栈 lookup 要算哪些能力。位正交(各管各),未置的不计算。 */
typedef ruint32 RexStackLookupMask;

enum {
  REX_STACK_LOOKUP_REGION        = 1 << 0,
  REX_STACK_LOOKUP_FRAME         = 1 << 1,
  REX_STACK_LOOKUP_BACKTRACE     = 1 << 2,
  REX_STACK_LOOKUP_CROSS_THREAD  = 1 << 3,
  REX_STACK_LOOKUP_ROBUST_UNWIND = 1 << 4,   /* 抗混淆容错解帧:预留未实现,置位即返 false */
};

typedef struct _RexStackLookup RexStackLookup;
typedef struct _RexHeapLookup RexHeapLookup;
typedef struct _RexVmLookup RexVmLookup;
typedef struct _RexMemoryLookup RexMemoryLookup;
typedef struct _RexHeapStats RexHeapStats;
typedef struct _RexVmStats RexVmStats;

/* 所属线程的栈区间(含 guard page);frame_pc 是该地址所处帧的函数地址(无帧为 0),
 * backtrace 是自该帧往上的调用链(未请求 / 解不出则 len=0)。 */
struct _RexStackLookup
{
  RexAddress base;
  rsize size;
  ruint64 thread_id;
  RexAddress frame_pc;
  ruint32 backtrace_len;
  RexAddress backtrace[REX_MEMORY_BACKTRACE_MAX];
  rbool is_current;
  rbool is_main;
};

/* base/size 是所属堆块,alloc_stack 是开辟栈(depth=0 或老块可能为空 / 哨兵)。 */
struct _RexHeapLookup
{
  RexAddress base;
  rsize size;
  ruint32 alloc_stack_len;
  RexAddress alloc_stack[REX_MEMORY_BACKTRACE_MAX];
};

/* base/size 是所属映射区,tag 是 VM user_tag(区域用途),alloc_stack 是开辟栈(同上)。 */
struct _RexVmLookup
{
  RexAddress base;
  rsize size;
  ruint32 tag;
  ruint32 alloc_stack_len;
  RexAddress alloc_stack[REX_MEMORY_BACKTRACE_MAX];
};

/* 镜像命中(image)直接给 rex_module 的富详情;SHARED_CACHE 合并区命中时 image.module 可能为空。 */
struct _RexMemoryLookup
{
  RexMemoryKind kind;
  union
  {
    RexStackLookup stack;
    RexModuleLookup image;
    RexHeapLookup heap;
    RexVmLookup vm;
  } detail;
};

struct _RexHeapStats
{
  ruint64 alloc_count;
  ruint64 free_count;
  ruint64 live_count;
  ruint64 live_bytes;
  ruint64 max_block;
  ruint64 lookup_count;
  ruint64 shadow_bytes;
  ruint64 node_bytes;
  ruint64 stack_bytes;
};

struct _RexVmStats
{
  ruint64 map_count;
  ruint64 unmap_count;
  ruint64 live_count;
  ruint64 live_bytes;
  ruint64 lookup_count;
  ruint64 tree_bytes;
};

/*
 * 覆盖边界(用得着才知道的坑)。
 *
 * 返 false 的判据是"各层容器均无记录",非"内核确认未映射" —— 下面每条盲区里的地址都会返 false。
 *
 * 堆:经 libmalloc 各 zone 派发的全覆盖;自带分配器(如 WebKit bmalloc)直接向 OS 要页、内部切块,不在覆盖内。
 *
 * VM:经 libsystem wrapper 的 vm_allocate/mmap 全覆盖;绕过 wrapper 的内联 svc 不可见。
 *     布防会预种整张 VM map(含共享缓存等巨型只读区),故 live_bytes 可达数 GB,是预种非泄漏。
 *
 * 栈:按线程经不经 libpthread 划 —— pthread_create / GCD / NSThread / std::thread 覆盖;
 *     裸 mach thread_create / 远程注入不覆盖。只查本进程。
 *
 * 镜像 / 共享缓存:经 rex_module 全局图解析(命中具体 dylib 段 → KIND_IMAGE,缓存合并区 → KIND_SHARED_CACHE);
 *     未加载映射区仍掉到 VM 兜底返 KIND_VM。
 */

REX_API rbool rex_memory_lookup(RexAddress address, REX_OUT RexMemoryLookup *output);

REX_API rbool rex_memory_lookup_stack(RexAddress address, RexStackLookupMask mask, REX_OUT RexStackLookup *output);
REX_API rbool rex_memory_lookup_image(RexAddress address, REX_OUT RexModuleLookup *output);
REX_API rbool rex_memory_lookup_heap(RexAddress address, REX_OUT RexHeapLookup *output);
REX_API rbool rex_memory_lookup_vm(RexAddress address, REX_OUT RexVmLookup *output);

/* max_depth:此后新记录抓几帧开辟栈的上限,0=不抓。首次调触发提前布防 + 搬存量块;可重复调以调整深度(含降回 0)。 */
REX_API rbool rex_memory_heap_monitor_enable(ruint32 max_depth);
REX_API rbool rex_memory_vm_monitor_enable(ruint32 max_depth);

REX_API rbool rex_memory_heap_stats(REX_OUT RexHeapStats *output);
REX_API rbool rex_memory_vm_stats(REX_OUT RexVmStats *output);

REX_API rbool rex_memory_heap_is_reallocating(void);

#ifdef __cplusplus
}
#endif

#endif /* REX_MEMORY_LOOKUP_H */
