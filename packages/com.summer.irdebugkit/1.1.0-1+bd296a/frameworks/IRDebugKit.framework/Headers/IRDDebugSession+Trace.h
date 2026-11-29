//
//  IRDDebugSession+Trace.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>
#import <IRDebugKit/IRDDebugSession+Image.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDTraceSyscallRequest : NSObject
/// -d / --duration：追踪时长（秒，默认 5.0；0 = 持续直到外部中断）
@property (nonatomic) double durationSeconds;
/// -c / --count：输出 N 条事件后自动停止（0 = 不限）
@property (nonatomic) NSUInteger maxCount;
/// -f / --filter：按 syscall 名或 VFS 路径模糊过滤（忽略大小写）
@property (nonatomic, copy, nullable) NSString *filter;
/// --files：仅输出 VFS_LOOKUP 文件路径访问事件
@property (nonatomic) BOOL filesOnly;
/// --all：输出全部 kdebug 事件（默认仅 BSD syscall + VFS_LOOKUP）
@property (nonatomic) BOOL allEvents;
+ (instancetype)defaultRequest;
@end

@interface IRDTraceSyscallEvent : NSObject
@property (nonatomic, readonly) NSUInteger seq;
@property (nonatomic, readonly) uint64_t threadID;
@property (nonatomic, readonly) uint32_t debugID;
@property (nonatomic, readonly, copy) NSString *name;
@property (nonatomic, readonly, copy, nullable) NSString *path;
@property (nonatomic, readonly) uint64_t arg0;
@property (nonatomic, readonly) uint64_t arg1;
@property (nonatomic, readonly) uint64_t arg2;
@property (nonatomic, readonly) uint64_t arg3;
@property (nonatomic, readonly, copy) NSString *formattedLine;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDTraceSyscallSummary : NSObject
@property (nonatomic, readonly, copy) NSString *stopReason;
@property (nonatomic, readonly) NSUInteger totalKernelEvents;
@property (nonatomic, readonly) NSUInteger emittedEvents;
@property (nonatomic, readonly) double elapsedSeconds;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDTraceSampleRequest : NSObject
/// -d / --duration：采样时长（秒，默认 3.0）
@property (nonatomic) double durationSeconds;
/// --interval：采样间隔毫秒数（默认 5ms = 200Hz，最小 1ms）
@property (nonatomic) NSUInteger intervalMs;
/// -T / --thread：采样线程：all（默认）| main | 序号 | 0xTID
@property (nonatomic, copy, nullable) NSString *threadSpec;
/// --app-only：仅统计主程序与应用包内模块（过滤系统库噪声）
@property (nonatomic) BOOL appOnly;
/// -i / --image：仅统计指定模块（逗号分隔）
@property (nonatomic, copy, nullable) NSString *imageSpec;
/// --running-only：仅统计处于 RUNNING 状态的活跃线程（跳过阻塞在 RunLoop/锁里的空闲线程）
@property (nonatomic) BOOL runningOnly;
/// --top：输出前 N 个热点函数（默认 25）
@property (nonatomic) NSUInteger topCount;
/// --depth：每次采样最大回溯帧数（默认 24）
@property (nonatomic) NSUInteger maxDepth;
+ (instancetype)defaultRequest;
@end

@interface IRDTraceSampleResult : NSObject
@property (nonatomic, readonly, copy) NSString *stopReason;
@property (nonatomic, readonly) double elapsedSeconds;
@property (nonatomic, readonly) NSUInteger sweepCount;
@property (nonatomic, readonly) NSUInteger totalSamples;
@property (nonatomic, readonly) NSUInteger matchedSamples;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *hotspots;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

#pragma mark - Execution Trace (idg trace exec)

typedef NS_ENUM(NSInteger, IRDTraceExecEngine) {
    IRDTraceExecEngineHardware = 0, // L1 零注入 ARM64 硬件断点 + 单步（默认）
    IRDTraceExecEngineQBDI     = 1, // L2 进程内 QBDI（预留，接入 IREX）
    IRDTraceExecEngineStalker  = 2, // L2 进程内 Frida Stalker（预留，接入 IREX）
};

typedef NS_ENUM(NSInteger, IRDTraceExecFollowMode) {
    IRDTraceExecFollowNone = 0, // 默认：不跟进子调用，使用硬件断点跨过 BL/BLR
    IRDTraceExecFollowApp  = 1, // 仅跟进主程序 / App Bundle / 入口模块内的子调用，自动跳过系统库
    IRDTraceExecFollowAll  = 2, // 跟进所有子调用
};

@interface IRDTraceExecRequest : NSObject
/// 执行引擎（默认 IRDTraceExecEngineHardware）
@property (nonatomic) IRDTraceExecEngine engine;
/// 位置参数：自动识别 0x... / Module+0xOffset / C 符号 / -[Cls sel:] / +[Cls sel:]
@property (nonatomic, copy, nullable) NSString *targetExpr;
/// -a / --address：显式地址或 Module+0xOffset
@property (nonatomic, copy, nullable) NSString *addressExpr;
/// -n / --name：显式 C 符号名或 ObjC 方法名
@property (nonatomic, copy, nullable) NSString *symbolName;
/// -i / --image：配合未加 slide 的 IDA 静态地址或限定模块
@property (nonatomic, copy, nullable) NSString *imageName;
/// -T / --thread：触发线程过滤：all（默认）| main | 序号 | 0xTID
@property (nonatomic, copy, nullable) NSString *threadSpec;
/// --from：调用者模块过滤（检查 LR 所在镜像，逗号分隔）
@property (nonatomic, copy, nullable) NSString *callerImageSpec;
/// --match-reg：寄存器触发条件（支持 =/==/!=/>/>=/</<=，如 "x0=123", "x1!=0"）
@property (nonatomic, copy, nullable) NSArray<NSString *> *matchRegs;
/// --match-str：指针指向的 C 串子串匹配（如 "x0:secret"）
@property (nonatomic, copy, nullable) NSArray<NSString *> *matchStrings;
/// --match-hex：指针指向的内存十六进制前缀匹配（如 "x0:deadbeef"）
@property (nonatomic, copy, nullable) NSArray<NSString *> *matchHexes;
/// --skip：跳过前 N 次满足触发条件的命中（默认 0）
@property (nonatomic) NSUInteger skipCount;
/// --until：执行到指定地址即停止（0x... 或 Module+0xOffset，为空则默认函数返回即停）
@property (nonatomic, copy, nullable) NSString *untilExpr;
/// --max-steps：最大指令步数安全阀（hw 默认 2000；qbdi/stalker 默认 0=不限，函数返回即停）
@property (nonatomic) NSUInteger maxSteps;
/// --timeout：等待触发及执行的总超时秒数（默认 30.0，0 = 不限）
@property (nonatomic) double timeoutSeconds;
/// 子调用跟进策略（默认 None = 跳过全部子调用）
@property (nonatomic) IRDTraceExecFollowMode followMode;
/// --calls-only：仅输出 CALL/SVC 事件，省略普通指令（内部仍维持跟踪）
@property (nonatomic) BOOL callsOnly;
/// --mem：开启内存读写值采集（在单步前后读取 LDR/STR 目标内存）
@property (nonatomic) BOOL includeMemory;
/// --call：主动调用模式（仅 L2 qbdi/stalker，使用 callArgs 直接调用目标函数并录制）
@property (nonatomic) BOOL callMode;
/// --arg：主动调用入参列表（按 x0..x7 顺序，支持 "s:str" / "hex:deadbeef" / "0x..." / 十进制）
@property (nonatomic, copy, nullable) NSArray<NSString *> *callArgs;
/// L2 Agent 加载模式（默认 dlopen）
@property (nonatomic) IRDImageLoadMode loadMode;
/// -o / --output：输出文件或目录（L2 默认落盘到 /var/mobile/Library/Caches/IRDebugKit/traces/<App>_<engine>_<target>_<ts>.rextrace）
@property (nonatomic, copy, nullable) NSString *outputPath;
+ (instancetype)defaultRequest;
@end

@interface IRDTraceExecProgress : NSObject
@property (nonatomic, readonly, copy) NSString *phase; // @"armed" | @"triggered" | @"recording"
@property (nonatomic, readonly) uint64_t threadID;
@property (nonatomic, readonly) double elapsedSeconds;
@property (nonatomic, readonly) uint64_t totalSteps;
@property (nonatomic, readonly) uint64_t recordsWritten;
@property (nonatomic, readonly) uint64_t bytesWritten;
@property (nonatomic, readonly) uint64_t stepsPerSec;
@property (nonatomic, readonly) uint64_t bytesPerSec;
@property (nonatomic, readonly) uint64_t ignoredCalls;
@property (nonatomic, readonly, copy) NSString *formattedLine;
@end

@interface IRDTraceExecStep : NSObject
@property (nonatomic, readonly) NSUInteger seq;
@property (nonatomic, readonly) uint64_t pc;
@property (nonatomic, readonly) uint32_t opcode;
@property (nonatomic, readonly, copy, nullable) NSString *moduleName;
@property (nonatomic, readonly) uint64_t moduleOffset;
@property (nonatomic, readonly, copy, nullable) NSString *symbolSummary;
@property (nonatomic, readonly, copy) NSString *disassembly;
@property (nonatomic, readonly) BOOL isCall;
@property (nonatomic, readonly) BOOL callSkipped;
@property (nonatomic, readonly) BOOL isReturn;
@property (nonatomic, readonly) BOOL isSvc;
@property (nonatomic, readonly) BOOL isExclusiveSkipped;
@property (nonatomic, readonly) uint64_t callTarget;
@property (nonatomic, readonly, copy, nullable) NSString *callTargetSymbol;
/// 寄存器变化列表，每项 @{ @"reg": @"x0", @"before": @"0x0", @"after": @"0x7b" }
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, NSString *> *> *regDiffs;
/// 可选内存访问记录，每项 @{ @"op": @"read"|"write", @"address": @"0x...", @"size": @(8), @"before": @"...", @"after": @"..." }
@property (nonatomic, readonly, copy, nullable) NSArray<NSDictionary<NSString *, id> *> *memoryAccesses;
@property (nonatomic, readonly, copy) NSString *formattedLine;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDTraceExecResult : NSObject
@property (nonatomic, readonly, copy) NSString *engineName;
@property (nonatomic, readonly, copy) NSString *stopReason;
@property (nonatomic, readonly) uint64_t threadID;
@property (nonatomic, readonly) uint64_t entryAddress;
@property (nonatomic, readonly, copy, nullable) NSString *entrySymbol;
@property (nonatomic, readonly) double elapsedSeconds;
@property (nonatomic, readonly) NSUInteger totalSteps;
@property (nonatomic, readonly) NSUInteger emittedSteps;
@property (nonatomic, readonly) NSUInteger callCount;
@property (nonatomic, readonly) NSUInteger skippedCallCount;
@property (nonatomic, readonly) NSUInteger exclusiveRegionCount;
@property (nonatomic, readonly) BOOL hasReturnValue;
@property (nonatomic, readonly) uint64_t returnValue;
@property (nonatomic, readonly) uint64_t memoryReadCount;
@property (nonatomic, readonly) uint64_t memoryWriteCount;
@property (nonatomic, readonly) uint64_t recordsWritten;
@property (nonatomic, readonly) uint64_t bytesWritten;
@property (nonatomic, readonly) uint64_t ignoredCallCount;
@property (nonatomic, readonly, copy, nullable) NSString *outputPath;
@property (nonatomic, readonly, copy) NSArray<IRDTraceExecStep *> *steps;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDDebugSession (Trace)

/// 基于内核 kdebug (sysctl KERN_KDEBUG) 订阅目标进程 BSD syscall 与 VFS_LOOKUP 路径流（零注入，需 root）。
/// 退出、超时或中断时均自动执行 KD_ENABLE=0 与 KD_REMOVE 还原内核状态。
- (nullable IRDTraceSyscallSummary *)traceSyscallsWithRequest:(IRDTraceSyscallRequest *)request
                                                   shouldStop:(BOOL (^ _Nullable)(void))shouldStop
                                                      onEvent:(BOOL (^)(IRDTraceSyscallEvent *event))onEvent
                                                        error:(NSError **)error;

/// 零注入高频调用栈采样与热点函数聚合排行（免注入、不占 kdebug 全局锁、自动过滤 IRWorkerThread）。
- (nullable IRDTraceSampleResult *)sampleHotspotsWithRequest:(IRDTraceSampleRequest *)request
                                                  shouldStop:(BOOL (^ _Nullable)(void))shouldStop
                                                       error:(NSError **)error;

/// 执行流追踪（L1 默认零注入 ARM64 硬件断点 + 单步；L2 支持 stalker / qbdi + .rextrace 落盘与实时进度）。
- (nullable IRDTraceExecResult *)traceExecWithRequest:(IRDTraceExecRequest *)request
                                                 when:(BOOL (^ _Nullable)(NSDictionary<NSString *, NSNumber *> *regs, uint64_t threadID))whenPredicate
                                           shouldStop:(BOOL (^ _Nullable)(void))shouldStop
                                               onStep:(BOOL (^ _Nullable)(IRDTraceExecStep *step))onStep
                                                error:(NSError **)error;

- (nullable IRDTraceExecResult *)traceExecWithRequest:(IRDTraceExecRequest *)request
                                                 when:(BOOL (^ _Nullable)(NSDictionary<NSString *, NSNumber *> *regs, uint64_t threadID))whenPredicate
                                           shouldStop:(BOOL (^ _Nullable)(void))shouldStop
                                               onStep:(BOOL (^ _Nullable)(IRDTraceExecStep *step))onStep
                                           onProgress:(void (^ _Nullable)(IRDTraceExecProgress *progress))onProgress
                                                error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
