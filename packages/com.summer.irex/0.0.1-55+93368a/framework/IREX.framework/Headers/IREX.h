#ifndef IREX_H
#define IREX_H

#include <IREX/rexdefs.h>
#include <IREX/rexmacho.h>
#include <IREX/rexmodule.h>
#include <IREX/rexmemorylookup.h>
#include <IREX/rexprocess.h>
#include <IREX/rexexceptor.h>
#include <IREX/rexbacktracer.h>
#include <IREX/rexsymbol.h>
#include <IREX/rextrace.h>
#include <IREX/rextracerecorder.h>

#ifdef __OBJC__
#import <Foundation/Foundation.h>
FOUNDATION_EXPORT double IREXVersionNumber;
FOUNDATION_EXPORT const unsigned char IREXVersionString[];
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if REX_ARCH_ARM

typedef struct _RexDobbyRegisterContext
{
  ruint32 reserved0;
  ruint32 sp;

  ruint32 reserved1;
  union
  {
    ruint32 r[13];
    struct
    {
      ruint32 r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12;
    } regs;
  } general;

  ruint32 lr;
} RexDobbyRegisterContext;

#elif REX_ARCH_ARM64

typedef union _RexDobbyFpReg
{
  rint128 q;
  struct
  {
    rdouble d1;
    rdouble d2;
  } d;
  struct
  {
    rfloat f1;
    rfloat f2;
    rfloat f3;
    rfloat f4;
  } f;
} RexDobbyFpReg;

typedef struct _RexDobbyRegisterContext
{
  ruint64 raw_lr;
  ruint64 sp;

  ruint64 nzcv;
  union
  {
    ruint64 x[29];
    struct
    {
      ruint64 x0, x1, x2, x3, x4, x5, x6, x7, x8, x9;
      ruint64 x10, x11, x12, x13, x14, x15, x16, x17, x18, x19;
      ruint64 x20, x21, x22, x23, x24, x25, x26, x27, x28;
    } regs;
  } general;

  ruint64 fp;
  ruint64 lr;

  /* q8-q31 require full FP register pack to be enabled. */
  union
  {
    RexDobbyFpReg q[32];
    struct
    {
      RexDobbyFpReg q0, q1, q2, q3, q4, q5, q6, q7;
      RexDobbyFpReg q8, q9, q10, q11, q12, q13, q14, q15;
      RexDobbyFpReg q16, q17, q18, q19, q20, q21, q22, q23;
      RexDobbyFpReg q24, q25, q26, q27, q28, q29, q30, q31;
    } regs;
  } floating;
} RexDobbyRegisterContext;

#elif REX_ARCH_X86

typedef struct _RexDobbyRegisterContext
{
  ruint32 reserved0;
  ruint32 esp;

  ruint32 reserved1;
  ruint32 flags;

  union
  {
    struct
    {
      ruint32 eax, ebx, ecx, edx, ebp, esp, edi, esi;
    } regs;
  } general;
} RexDobbyRegisterContext;

#elif REX_ARCH_X64

typedef struct _RexDobbyRegisterContext
{
  union
  {
    struct
    {
      ruint64 rax, rbx, rcx, rdx, rbp, rsp, rdi, rsi;
      ruint64 r8, r9, r10, r11, r12, r13, r14, r15;
    } regs;
  } general;

  ruint64 reserved0;
  ruint64 flags;
  ruint64 ret;
} RexDobbyRegisterContext;

#endif

typedef void (*RexDobbyInstrumentFunc)(rpointer address, RexDobbyRegisterContext *context);
typedef ruintptr (*RexDobbyAllocNearCodeFunc)(ruint32 size, ruintptr pos, rsize range);

/* Borrowed version string for the loaded library. */
REX_API const rchar *rex_version(void);

REX_API rbool rex_dobby_code_patch(rpointer address, ruint8 *buffer, ruint32 buffer_size);
REX_API rbool rex_dobby_hook(rpointer address, rpointer fake_func, REX_OUT rpointer *output_origin_func);

REX_API rbool rex_dobby_instrument(rpointer address, RexDobbyInstrumentFunc pre_handler);
REX_API rbool rex_dobby_enable_instrument(rpointer address);
REX_API rbool rex_dobby_disable_instrument(rpointer address);

REX_API rbool rex_dobby_destroy(rpointer address);

REX_API const rchar *rex_dobby_get_version(void);
REX_API rpointer rex_dobby_symbol_resolver(const rchar *image_name, const rchar *symbol_name);

REX_API void rex_dobby_set_near_trampoline(rbool enable);
REX_API void rex_dobby_register_alloc_near_code_callback(RexDobbyAllocNearCodeFunc handler);
REX_API void rex_dobby_set_options(rbool enable_near_trampoline, RexDobbyAllocNearCodeFunc alloc_near_code_callback);

typedef enum {
  REX_HOOK_OK                =  0,
  REX_HOOK_SYMBOL_NOT_FOUND  = -1,
  REX_HOOK_SCOPE_UNSUPPORTED = -2,
  REX_HOOK_WRONG_ARGUMENT    = -3,
  REX_HOOK_BACKEND_FAILED    = -4,
  REX_HOOK_PARTIAL           = -5,
} RexHookResult;

typedef struct _RexRebind RexRebind;
typedef struct _RexRebinding RexRebinding;

typedef enum {
  REX_MODULE_CALLER,
  REX_MODULE_CALLEE,
} RexModuleKind;

typedef rbool (*RexRebindFilterFunc)(RexModuleKind kind, const rchar *module, const rchar *symbol, rpointer user_data);

struct _RexRebinding
{
  REX_IN const rchar *symbol;
  REX_IN rpointer replacement;
  REX_IN RexRebindFilterFunc filter;   /* NULL = global */
  REX_IN rpointer user_data;
  REX_OUT rpointer original;
  REX_OUT RexRebind *hook;
  REX_OUT RexHookResult result;
};

REX_API RexHookResult rex_rebind_symbols(RexRebinding rebindings[], ruint32 count);
REX_API RexHookResult rex_unbind_symbol(RexRebind *self);

#ifdef __cplusplus
}
#endif

#endif
