/*
 * Rex — 动态 Trace 会话:生命周期、关注范围与执行控制。
 *
 * 本期(020)只产出 BEGIN / STOPPING / END 三类生命周期通知;执行事件的载荷形状已在此
 * 定稿并固定 union 大小,但本期不投递任何执行事件。
 *
 * 解除跟踪是异步的:成功只表示请求已被接受。会话先进入 STOPPING 并投递同名通知,真正
 * 解除后才以 REQUESTED 为原因投递唯一一次 END。跨线程请求的完成时机取决于目标线程何时
 * 到达下一个安全边界,无时限承诺。
 *
 * 释放是非阻塞的:立即交还所有权并停止投递一切事件。func 为 NULL 时不再有任何通知,调用方
 * 可自行决定何时释放其 user_data;传入 func 则在 backend 真正清理完毕后通知一次,该通知发生
 * 在库内清理线程上,不是调用 free 的线程。释放不隐式停止 backend:仍在跟踪且未请求解除、
 * 或正处于同步受控执行时释放,属于调用方违约。
 */
#ifndef REX_TRACE_H
#define REX_TRACE_H

#include <IREX/rexdefs.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REX_TRACE_BLOCK_ID_NONE ((ruint64) 0)
#define REX_TRACE_CALL_ID_NONE ((ruint64) 0)
#define REX_TRACE_ALLOC_ID_NONE ((ruint64) 0)
#define REX_TRACE_MAX_MEMORY_ACCESSES ((ruint32) 2)
#define REX_TRACE_MAX_OPERANDS ((ruint32) 6)
#define REX_TRACE_LOOP_MAX_DISTINCT ((ruint32) 64)

typedef struct _RexModule RexModule;
typedef struct _RexModuleLookup RexModuleLookup;
typedef struct _RexTraceSession RexTraceSession;
typedef struct _RexStalkerSession RexStalkerSession;
typedef struct _RexQbdiSession RexQbdiSession;
typedef struct _RexTraceRangeDetails RexTraceRangeDetails;
typedef struct _RexTraceOperand RexTraceOperand;
typedef struct _RexTraceInstruction RexTraceInstruction;
typedef struct _RexTraceCallEvent RexTraceCallEvent;
typedef struct _RexTraceFunctionEvent RexTraceFunctionEvent;
typedef struct _RexTraceBlockEvent RexTraceBlockEvent;
typedef struct _RexTraceMemoryAccess RexTraceMemoryAccess;
typedef struct _RexTraceMemoryAccessEvent RexTraceMemoryAccessEvent;
typedef struct _RexTraceMemoryAllocEvent RexTraceMemoryAllocEvent;
typedef struct _RexTraceMemoryFreeEvent RexTraceMemoryFreeEvent;
typedef struct _RexTraceSvcEvent RexTraceSvcEvent;
typedef union _RexTraceEvent RexTraceEvent;
typedef struct _RexTraceEventContext RexTraceEventContext;
typedef struct _RexTraceStalkerStats RexTraceStalkerStats;
typedef struct _RexTraceQbdiStats RexTraceQbdiStats;
typedef struct _RexTraceStats RexTraceStats;
typedef struct _RexTraceLimits RexTraceLimits;
typedef struct _RexTraceLimitInfo RexTraceLimitInfo;

typedef ruint32 RexTraceEngine;
typedef ruint32 RexTraceState;
typedef ruint32 RexTraceStopReason;
typedef ruint32 RexTraceCode;
typedef ruint64 RexTraceEventType;
typedef ruint64 RexTraceEventMask;
typedef ruint32 RexTracePhase;
typedef ruint32 RexTraceInsnGroup;
typedef ruint32 RexTraceInsnFlags;
typedef ruint32 RexTraceOperandKind;
typedef ruint32 RexTraceAccessMode;
typedef ruint16 RexTraceRegId;
typedef ruint32 RexTraceCallKind;
typedef ruint32 RexTraceCallInstruction;
typedef ruint32 RexTraceMemoryFlags;
typedef ruint32 RexTraceMemoryAllocKind;
typedef ruint32 RexTraceMemoryFreeKind;
typedef ruint32 RexTraceLimitKind;
typedef ruint32 RexTraceLimitAction;

typedef rbool (*RexTraceRangeFunc)(const RexTraceRangeDetails *details, rpointer user_data);
typedef void (*RexTraceEventFunc)(const RexTraceEventContext *context, rpointer user_data);
typedef void (*RexTraceReleasedFunc)(rpointer user_data);
typedef RexTraceLimitAction (*RexTraceLimitFunc)(const RexTraceLimitInfo *info, rpointer user_data);

enum {
  REX_TRACE_ENGINE_NONE    = 0,
  REX_TRACE_ENGINE_STALKER = 1,
  REX_TRACE_ENGINE_QBDI    = 2,
};

enum {
  REX_TRACE_STATE_INITIALIZED = 0,
  REX_TRACE_STATE_RUNNING     = 1,
  REX_TRACE_STATE_STOPPING    = 2,
  REX_TRACE_STATE_STOPPED     = 3,
};

enum {
  REX_TRACE_STOP_NONE          = 0,
  REX_TRACE_STOP_COMPLETED     = 1,
  REX_TRACE_STOP_REQUESTED     = 2,
  REX_TRACE_STOP_SAFETY_LIMIT  = 3,
  REX_TRACE_STOP_ERROR         = 4,
};

enum {
  REX_TRACE_CODE_OK                  = 0,
  REX_TRACE_CODE_INVALID_ARGUMENT    = 1,
  REX_TRACE_CODE_INVALID_STATE       = 2,
  REX_TRACE_CODE_CONFIGURATION_FROZEN = 3,
  REX_TRACE_CODE_NO_RANGES           = 4,
  REX_TRACE_CODE_WRONG_THREAD        = 5,
  REX_TRACE_CODE_NOT_SUPPORTED       = 6,
  REX_TRACE_CODE_NOT_FOUND           = 7,
  REX_TRACE_CODE_OUT_OF_MEMORY       = 8,
  REX_TRACE_CODE_BACKEND             = 9,
};

enum {
  REX_TRACE_EVENT_NONE         = 0,
  REX_TRACE_EVENT_INSTRUCTION  = 1 << 0,
  REX_TRACE_EVENT_CALL         = 1 << 1,
  REX_TRACE_EVENT_FUNCTION     = 1 << 2,
  REX_TRACE_EVENT_BLOCK_BEGIN  = 1 << 3,
  REX_TRACE_EVENT_BLOCK_END    = 1 << 4,
  REX_TRACE_EVENT_MEMORY_READ  = 1 << 5,
  REX_TRACE_EVENT_MEMORY_WRITE = 1 << 6,
  REX_TRACE_EVENT_MEMORY_ALLOC = 1 << 7,
  REX_TRACE_EVENT_MEMORY_FREE  = 1 << 8,
  REX_TRACE_EVENT_SVC_BEFORE   = 1 << 9,
  REX_TRACE_EVENT_SVC_AFTER    = 1 << 10,
  REX_TRACE_EVENT_BEGIN        = 1 << 11,
  REX_TRACE_EVENT_STOPPING     = 1 << 12,
  REX_TRACE_EVENT_END          = 1 << 13,
};

#define REX_TRACE_EVENT_ALL ((RexTraceEventMask) 0x0000000000003fffULL)

enum {
  REX_TRACE_PHASE_NONE       = 0,
  REX_TRACE_PHASE_BEFORE     = 1,
  REX_TRACE_PHASE_AFTER      = 2,
  REX_TRACE_PHASE_RESUME     = 3,
  REX_TRACE_PHASE_INCOMPLETE = 4,
};

enum {
  REX_TRACE_INSN_GROUP_INVALID       = 0,
  REX_TRACE_INSN_GROUP_RESERVED      = 1,
  REX_TRACE_INSN_GROUP_SVE           = 2,
  REX_TRACE_INSN_GROUP_LOAD_STORE    = 3,
  REX_TRACE_INSN_GROUP_BRANCH_SYS    = 4,
  REX_TRACE_INSN_GROUP_DATA_PROC_REG = 5,
  REX_TRACE_INSN_GROUP_DATA_PROC_IMM = 6,
  REX_TRACE_INSN_GROUP_FLOAT_SIMD    = 7,
};

enum {
  REX_TRACE_INSN_FLAG_NONE         = 0,
  REX_TRACE_INSN_FLAG_BRANCH       = 1 << 0,
  REX_TRACE_INSN_FLAG_CALL         = 1 << 1,
  REX_TRACE_INSN_FLAG_RETURN       = 1 << 2,
  REX_TRACE_INSN_FLAG_LOAD         = 1 << 3,
  REX_TRACE_INSN_FLAG_STORE        = 1 << 4,
  REX_TRACE_INSN_FLAG_SVC          = 1 << 5,
  REX_TRACE_INSN_FLAG_CONDITIONAL  = 1 << 6,
  REX_TRACE_INSN_FLAG_UPDATE_FLAGS = 1 << 7,
};

enum {
  REX_TRACE_OPERAND_INVALID = 0,
  REX_TRACE_OPERAND_REG     = 1,
  REX_TRACE_OPERAND_IMM     = 2,
};

enum {
  REX_TRACE_ACCESS_NONE       = 0,
  REX_TRACE_ACCESS_READ       = 1,
  REX_TRACE_ACCESS_WRITE      = 2,
  REX_TRACE_ACCESS_READ_WRITE = 3,
};

/*
 * 通用 ARM64 寄存器编号与位图约定:
 * - read_gpr_mask / write_gpr_mask: bit 0..28 对应 X0..X28(含 W0..W28),
 *   bit 29 = FP(X29/W29), bit 30 = LR(X30/W30), bit 31 = SP/WSP, bit 32 = NZCV。
 * - read_fpr_mask / write_fpr_mask: bit 0..31 对应 V0..V31(含 Q/D/S/H/B 0..31)。
 */
enum {
  REX_TRACE_REG_INVALID = 0,
  REX_TRACE_REG_X0      = 1,
  REX_TRACE_REG_X28     = 29,
  REX_TRACE_REG_FP      = 30,
  REX_TRACE_REG_LR      = 31,
  REX_TRACE_REG_SP      = 32,
  REX_TRACE_REG_NZCV    = 33,
  REX_TRACE_REG_W0      = 40,
  REX_TRACE_REG_W30     = 70,
  REX_TRACE_REG_WSP     = 71,
  REX_TRACE_REG_V0      = 80,
  REX_TRACE_REG_V31     = 111,
  REX_TRACE_REG_Q0      = 112,
  REX_TRACE_REG_Q31     = 143,
  REX_TRACE_REG_D0      = 144,
  REX_TRACE_REG_D31     = 175,
  REX_TRACE_REG_S0      = 176,
  REX_TRACE_REG_S31     = 207,
  REX_TRACE_REG_H0      = 208,
  REX_TRACE_REG_H31     = 239,
  REX_TRACE_REG_B0      = 240,
  REX_TRACE_REG_B31     = 271,
};

#define REX_TRACE_GPR_BIT(index) ((ruint64) 1ULL << (index))
#define REX_TRACE_GPR_BIT_FP     REX_TRACE_GPR_BIT(29)
#define REX_TRACE_GPR_BIT_LR     REX_TRACE_GPR_BIT(30)
#define REX_TRACE_GPR_BIT_SP     REX_TRACE_GPR_BIT(31)
#define REX_TRACE_GPR_BIT_NZCV   REX_TRACE_GPR_BIT(32)
#define REX_TRACE_FPR_BIT(index) ((ruint32) 1U << (index))

enum {
  REX_TRACE_CALL_UNKNOWN  = 0,
  REX_TRACE_CALL_INTERNAL = 1,
  REX_TRACE_CALL_STUB     = 2,
};

enum {
  REX_TRACE_CALL_INSTRUCTION_UNKNOWN = 0,
  REX_TRACE_CALL_INSTRUCTION_BL      = 1,
  REX_TRACE_CALL_INSTRUCTION_BLR     = 2,
  REX_TRACE_CALL_INSTRUCTION_B       = 3,
  REX_TRACE_CALL_INSTRUCTION_BR      = 4,
};

enum {
  REX_TRACE_MEMORY_NONE             = 0,
  REX_TRACE_MEMORY_UNKNOWN_SIZE     = 1 << 0,
  REX_TRACE_MEMORY_MINIMUM_SIZE     = 1 << 1,
  REX_TRACE_MEMORY_HAS_BEFORE_VALUE = 1 << 2,
  REX_TRACE_MEMORY_HAS_AFTER_VALUE  = 1 << 3,
};

enum {
  REX_TRACE_MEMORY_ALLOC_UNKNOWN   = 0,
  REX_TRACE_MEMORY_ALLOC_MALLOC    = 1,
  REX_TRACE_MEMORY_ALLOC_NEW       = 2,
  REX_TRACE_MEMORY_ALLOC_NEW_ARRAY = 3,
  REX_TRACE_MEMORY_ALLOC_CUSTOM    = 4,
};

enum {
  REX_TRACE_MEMORY_FREE_UNKNOWN      = 0,
  REX_TRACE_MEMORY_FREE_FREE         = 1,
  REX_TRACE_MEMORY_FREE_DELETE       = 2,
  REX_TRACE_MEMORY_FREE_DELETE_ARRAY = 3,
};

enum {
  REX_TRACE_LIMIT_NONE         = 0,
  REX_TRACE_LIMIT_INSTRUCTIONS = 1,
  REX_TRACE_LIMIT_BLOCKS       = 2,
  REX_TRACE_LIMIT_LOOP         = 3,
};

enum {
  REX_TRACE_LIMIT_ACTION_STOP     = 0,
  REX_TRACE_LIMIT_ACTION_CONTINUE = 1,
};

struct _RexTraceRangeDetails
{
  RexMemoryRange range;

  RexModule *module;

  RexMemoryRange segment_range;
  const rchar *segment_name;

  RexMemoryRange section_range;
  const rchar *section_name;
};

struct _RexTraceOperand
{
  RexTraceOperandKind kind;
  RexTraceAccessMode access;
  ruint8 size;
  rbool is_implicit;
  union {
    RexTraceRegId reg;
    rint64 imm;
  };
};

struct _RexTraceInstruction
{
  RexAddress address;
  ruint32 opcode;
  RexTraceInsnGroup group;
  RexTraceInsnFlags flags;
  ruint8 operand_count;
  RexTraceOperand operands[REX_TRACE_MAX_OPERANDS];
  ruint64 read_gpr_mask;
  ruint64 write_gpr_mask;
  ruint32 read_fpr_mask;
  ruint32 write_fpr_mask;
  const rchar *mnemonic;
  const rchar *disassembly;
};

struct _RexTraceCallEvent
{
  RexTraceEventType type;
  ruint64 call_id;
  ruint64 parent_call_id;
  ruint32 depth;
  RexTraceCallKind kind;
  RexTraceCallInstruction instruction;
  RexAddress call_pc;
  RexAddress return_pc;
  RexAddress target;
  const RexModuleLookup *target_lookup;
  const RexCpuContext *before_context;
  const RexCpuContext *after_context;
};

struct _RexTraceFunctionEvent
{
  RexTraceEventType type;
  RexMemoryRange previous;
  RexMemoryRange current;
  const RexModuleLookup *previous_lookup;
  const RexModuleLookup *current_lookup;
};

struct _RexTraceBlockEvent
{
  RexTraceEventType type;
  ruint64 block_id;
  ruint64 previous_block_id;
  RexAddress start;
  RexAddress end;
};

struct _RexTraceMemoryAccess
{
  RexAddress address;
  rsize size;
  const ruint8 *before_value;
  rsize before_value_size;
  const ruint8 *after_value;
  rsize after_value_size;
  RexTraceMemoryFlags flags;
};

struct _RexTraceMemoryAccessEvent
{
  RexTraceEventType type;
  ruint32 access_count;
  RexTraceMemoryAccess accesses[REX_TRACE_MAX_MEMORY_ACCESSES];
};

struct _RexTraceMemoryAllocEvent
{
  RexTraceEventType type;
  ruint64 alloc_id;
  ruint64 call_id;
  RexTraceMemoryAllocKind kind;
  RexAddress allocator_stub;
  RexAddress call_pc;
  RexAddress return_pc;
  RexAddress address;
  rsize requested_size;
};

struct _RexTraceMemoryFreeEvent
{
  RexTraceEventType type;
  ruint64 alloc_id;
  ruint64 call_id;
  RexTraceMemoryFreeKind kind;
  RexAddress deallocator_stub;
  RexAddress call_pc;
  RexAddress return_pc;
  RexAddress address;
  rsize allocated_size;
};

struct _RexTraceSvcEvent
{
  RexTraceEventType type;
  ruint32 immediate;
  rbool has_immediate;
};

union _RexTraceEvent
{
  RexTraceEventType type;
  RexTraceCallEvent call;
  RexTraceFunctionEvent function;
  RexTraceBlockEvent block;
  RexTraceMemoryAccessEvent memory;
  RexTraceMemoryAllocEvent memory_alloc;
  RexTraceMemoryFreeEvent memory_free;
  RexTraceSvcEvent svc;
};

struct _RexTraceEventContext
{
  const RexTraceEvent *events;
  ruint32 event_count;
  const RexTraceSession *session;
  RexAddress pc;
  RexTracePhase phase;
  const RexCpuContext *cpu_context;
  const RexTraceInstruction *insn;
  const RexTraceInstruction *prev_insn;
  const RexCpuContext *prev_cpu_context;
};

struct _RexTraceStalkerStats
{
  ruint64 compiled_block_count;
  ruint64 executed_block_count;
};

struct _RexTraceQbdiStats
{
  ruint64 cached_instruction_count;
};

struct _RexTraceStats
{
  RexTraceEngine engine;
  ruint64 elapsed_ns;

  ruint64 instruction_count;
  ruint64 block_count;
  ruint64 call_count;
  ruint64 incomplete_call_count;
  ruint64 stub_call_count;
  ruint64 function_transition_count;

  ruint64 memory_read_count;
  ruint64 memory_read_bytes;
  ruint64 memory_write_count;
  ruint64 memory_write_bytes;
  ruint64 memory_alloc_count;
  ruint64 memory_allocated_bytes;
  ruint64 memory_free_count;

  ruint64 svc_count;

  ruint64 exclusive_region_count;
  ruint64 coverage_gap_count;

  union {
    RexTraceStalkerStats stalker;
    RexTraceQbdiStats qbdi;
  };
};

struct _RexTraceLimits
{
  ruint64 max_instructions;
  ruint64 max_blocks;
  ruint32 loop_window_blocks;
  ruint32 loop_max_distinct;
};

struct _RexTraceLimitInfo
{
  RexTraceLimitKind kind;
  ruint64 current_instructions;
  ruint64 current_blocks;
  ruint32 loop_window_blocks;
  ruint32 loop_distinct_count;
  RexAddress loop_blocks[REX_TRACE_LOOP_MAX_DISTINCT];
};

REX_API const rchar *rex_trace_get_error(void);

REX_API RexTraceSession *rex_trace_session_new(RexTraceEngine engine);
REX_API void rex_trace_session_free(RexTraceSession *session, RexTraceReleasedFunc func, rpointer user_data);

REX_API RexTraceEngine rex_trace_session_get_engine(const RexTraceSession *session);
REX_API RexStalkerSession *rex_trace_session_as_stalker(RexTraceSession *session);
REX_API RexQbdiSession *rex_trace_session_as_qbdi(RexTraceSession *session);

REX_API rbool rex_trace_session_follow_module(RexTraceSession *session, RexModule *module);
REX_API rbool rex_trace_session_follow_range(RexTraceSession *session, const RexMemoryRange *range);
REX_API rbool rex_trace_session_exclude(RexTraceSession *session, const RexMemoryRange *range);
REX_API rbool rex_trace_session_clear_all_ranges(RexTraceSession *session);
REX_API rbool rex_trace_session_enumerate_followed(RexTraceSession *session, RexTraceRangeFunc func, rpointer user_data);

REX_API RexTraceState rex_trace_session_get_state(const RexTraceSession *session);
REX_API RexTraceStopReason rex_trace_session_get_stop_reason(const RexTraceSession *session);
REX_API RexTraceEventMask rex_trace_session_get_supported_events(const RexTraceSession *session);
REX_API RexTraceEventMask rex_trace_session_get_events(const RexTraceSession *session);
REX_API rbool rex_trace_session_set_event_callback(RexTraceSession *session, RexTraceEventMask events, RexTraceEventFunc func, rpointer user_data);
REX_API rbool rex_trace_session_set_limits(RexTraceSession *session, const RexTraceLimits *limits, RexTraceLimitFunc func, rpointer user_data);
REX_API rbool rex_trace_session_get_stats(const RexTraceSession *session, REX_OUT RexTraceStats *output);

REX_API RexTraceCode rex_stalker_session_follow_current(RexStalkerSession *session);
REX_API RexTraceCode rex_stalker_session_follow_thread(RexStalkerSession *session, RexThreadId thread_id);
REX_API RexTraceCode rex_stalker_session_activate(RexStalkerSession *session, RexAddress target);
REX_API RexTraceCode rex_stalker_session_deactivate(RexStalkerSession *session);
REX_API rbool rex_stalker_session_unfollow(RexStalkerSession *session);

REX_API rbool rex_qbdi_session_set_context(RexQbdiSession *session, const RexCpuContext *input);
REX_API rbool rex_qbdi_session_get_context(const RexQbdiSession *session, REX_OUT RexCpuContext *output);
REX_API RexTraceCode rex_qbdi_session_run(RexQbdiSession *session, RexAddress start, RexAddress stop);
REX_API RexTraceCode rex_qbdi_session_call(RexQbdiSession *session, RexAddress function, const ruint64 *arguments, ruint32 argument_count, REX_OUT ruint64 *return_value);

#ifdef __cplusplus
}
#endif

#endif /* REX_TRACE_H */
