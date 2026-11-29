/*
 * Rex — 逆向底座库(纯 C)
 * rexexceptor.h —— 异常拦截/派发子系统。对标 frida-gum `gumexceptor`:装进程级异常 handler、
 * 拿现场(线程/类型/地址/寄存器)、可改现场决定放行或透传;另有 try/catch 作用域保护试探性执行。
 *
 * 封装 gumexceptor(GObject 藏在不透明句柄后);硬件断点命中经本模块派发(上膛在 rex_process)。
 * 现场寄存器复用 rexdefs.h 的 RexCpuContext(与 GumCpuContext 同布局,改了回写生效)。
 */
#ifndef REX_EXCEPTOR_H
#define REX_EXCEPTOR_H

#include <IREX/rexdefs.h>
#include <IREX/rexprocess.h>   /* RexThreadId · RexMemoryOperation */
#include <setjmp.h>           /* try/catch 作用域的 jmp_buf(darwin) */

#ifdef __cplusplus
extern "C" {
#endif

/* —— typedef 区域 —— */

typedef struct _RexExceptor RexExceptor;             /* 不透明句柄(封 GumExceptor) */

typedef ruint32 RexExceptionType;                    /* 异常类型(枚举,见下) */
typedef ruint32 RexExceptorMode;                     /* 派发模式(枚举,见下) */

typedef struct _RexExceptionDetails RexExceptionDetails;
typedef struct _RexExceptorScope RexExceptorScope;

/* 返 true=已处理(改现场后放行);false=透传下一 handler / 系统默认。 */
typedef rbool (*RexExceptionHandler)(RexExceptionDetails *details, rpointer user_data);

/* —— 枚举 —— */

enum {
  REX_EXCEPTION_ABORT = 1,
  REX_EXCEPTION_ACCESS_VIOLATION,
  REX_EXCEPTION_GUARD_PAGE,
  REX_EXCEPTION_ILLEGAL_INSTRUCTION,
  REX_EXCEPTION_STACK_OVERFLOW,
  REX_EXCEPTION_ARITHMETIC,
  REX_EXCEPTION_BREAKPOINT,
  REX_EXCEPTION_SINGLE_STEP,
  REX_EXCEPTION_SYSTEM,
};

enum {
  REX_EXCEPTOR_MODE_FULL = 0,     /* handler + try/catch 全开(默认) */
  REX_EXCEPTOR_MODE_HANDLER_ONLY, /* 只 handler,不接管 try/catch */
  REX_EXCEPTOR_MODE_OFF,          /* 关闭(卸异常端口) */
};

/* —— 异常详情 —— */

/*
 * 一次异常的现场。context 可改、改了回写生效。memory 仅访存类异常(ACCESS_VIOLATION/GUARD_PAGE)有意义:
 * operation=读/写/执行、address=目标访存地址。native 是原生 mach 异常上下文(高级用途)。指针成员仅回调内有效。
 */
struct _RexExceptionDetails
{
  RexThreadId thread_id;
  RexExceptionType type;
  RexAddress address;                 /* 出错指令地址 */
  struct
  {
    RexMemoryOperation operation;
    RexAddress address;
  } memory;
  RexCpuContext context;
  rpointer native;
};

/*
 * try/catch 作用域(setjmp 式)。exception 在 catch 分支有效;其余为私有状态,勿读写。
 * 用 rex_exceptor_try(exc, &scope) 起,配 else 分支即 catch。
 */
struct _RexExceptorScope
{
  RexExceptionDetails exception;

  /*< private >*/
  rbool occurred;
  rpointer reserved[2];
  jmp_buf env;
  RexExceptorScope *next;
};

/* —— 生命周期 + handler —— */

REX_API RexExceptor *rex_exceptor_obtain(void);      /* 单例;不归调用方 free */
REX_API void rex_exceptor_set_mode(RexExceptorMode mode);

REX_API void rex_exceptor_add(RexExceptor *self, RexExceptionHandler func, rpointer user_data);
REX_API void rex_exceptor_remove(RexExceptor *self, RexExceptionHandler func, rpointer user_data);

REX_API rbool rex_exceptor_has_scope(RexExceptor *self, RexThreadId thread_id);
REX_API const rchar *rex_exception_type_to_string(RexExceptionType type);   /* 静态串,不需 free */

/* —— try/catch 作用域(试探性执行,崩了本地恢复) —— */
/*
 *   RexExceptorScope scope;
 *   if (rex_exceptor_try(exc, &scope)) {
 *     ... 可能崩的代码 ...
 *   } else {
 *     ... scope.exception 有详情,进程不挂 ...
 *   }
 */
REX_API void rex_exceptor_prepare_try(RexExceptor *self, RexExceptorScope *scope);
REX_API rbool rex_exceptor_catch(RexExceptor *self, RexExceptorScope *scope);

#define rex_exceptor_try(self, scope) \
    (rex_exceptor_prepare_try((self), (scope)), setjmp((scope)->env) == 0)

/* —— iOS block 便利:block 版通用 handler —— */

#if REX_OS_DARWIN && defined(__BLOCKS__) && !defined(REX_NO_BLOCKS)
typedef rbool (^RexExceptionBlock)(RexExceptionDetails *details);

REX_API void rex_exceptor_add_b(RexExceptor *self, RexExceptionBlock block);
REX_API void rex_exceptor_remove_b(RexExceptor *self, RexExceptionBlock block);
#endif

#ifdef __cplusplus
}
#endif

#endif // REX_EXCEPTOR_H
