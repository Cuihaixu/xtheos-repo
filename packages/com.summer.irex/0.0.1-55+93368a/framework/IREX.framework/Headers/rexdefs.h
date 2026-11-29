/*
 * IREX — 逆向底座库(纯 C)
 * rexdefs.h —— rex 基础数据类型层。所有 rex 接口的标量类型都用这里的 r 前缀类型。
 */

#ifndef REX_DEFS_H
#define REX_DEFS_H

#include <IREX/rexplatform.h>

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* 导出宏:编译 IREX 自身(REX_BUILD)时标 visibility(default),消费方为空。 */
#if defined(REX_BUILD)
#  define REX_API __attribute__((visibility("default")))
#else
#  define REX_API
#endif

/* 参数 / 结构体字段的方向标注(展开为空,仅供阅读):REX_IN 入(只读),REX_OUT 出(被写)。 */
#define REX_IN
#define REX_OUT

/* 库加载时自动执行(load-time constructor):REX_CONSTRUCTOR(name) { ... } */
#define REX_CONSTRUCTOR(name) __attribute__((constructor)) static void name(void)

#ifdef __cplusplus
extern "C" {
#endif

typedef char rchar;
typedef bool rbool;

typedef int8_t rint8;
typedef uint8_t ruint8;
typedef int16_t rint16;
typedef uint16_t ruint16;
typedef int32_t rint32;
typedef uint32_t ruint32;
typedef int64_t rint64;
typedef uint64_t ruint64;

#if defined(__SIZEOF_INT128__)
typedef __int128 rint128;
typedef unsigned __int128 ruint128;
#endif

typedef size_t rsize;
typedef uintptr_t ruintptr;
typedef float rfloat;
typedef double rdouble;
typedef void *rpointer;
typedef const void *rconstpointer;

typedef ruint64 RexAddress;
typedef ruint64 RexThreadId;

#define REX_ADDRESS(a) ((RexAddress) (ruintptr) (a))
#define REX_POINTER(a) ((rpointer) (ruintptr) (a))
#define REX_CONSTPOINTER(a) ((rconstpointer) (ruintptr) (a))
#define REX_ADDRESS_MAX ((RexAddress) UINT64_MAX)

/* 跨模块共享的基础内存类型(rex_module / rex_macho 等都要;放地基头避免互相耦合)。 */
typedef struct _RexMemoryRange RexMemoryRange;

/* 一段地址区间:[base, base + size)。 */
struct _RexMemoryRange
{
  RexAddress base;
  rsize size;
};

/* 页保护(位掩码组合)。 */
typedef ruint32 RexPageProtection;

enum {
  REX_PAGE_NO_ACCESS = 0,
  REX_PAGE_READ      = 1 << 0,
  REX_PAGE_WRITE     = 1 << 1,
  REX_PAGE_EXECUTE   = 1 << 2,
};

/*
 * 完整线程寄存器现场(中立、通用):rex_process 读写、将来 exceptor / 调试器共用,故按架构给全
 * (GP + SIMD)。arm64e 的 pc/lr 等含 PAC 签名 —— 如实给原值,是否剥离由消费方定。
 */
typedef union _RexVectorReg RexVectorReg;
typedef struct _RexCpuContext RexCpuContext;

union _RexVectorReg
{
  ruint8 q[16];
  rdouble d;
  rfloat s;
  ruint16 h;
  ruint8 b;
};

#if REX_ARCH_ARM64

struct _RexCpuContext
{
  ruint64 pc;
  ruint64 sp;
  ruint64 nzcv;

  ruint64 x[29];
  ruint64 fp;
  ruint64 lr;

  RexVectorReg v[32];
};

#elif REX_ARCH_X64

struct _RexCpuContext
{
  ruint64 rip;

  ruint64 r15, r14, r13, r12, r11, r10, r9, r8;
  ruint64 rdi, rsi, rbp, rsp, rbx, rdx, rcx, rax;
};

#endif

#ifdef __cplusplus
}
#endif

#endif /* REX_DEFS_H */
