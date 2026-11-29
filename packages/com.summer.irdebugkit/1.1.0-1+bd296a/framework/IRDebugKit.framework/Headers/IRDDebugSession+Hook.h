//
//  IRDDebugSession+Hook.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>
#import <IRDebugKit/IRDDebugSession+Image.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, IRDHookMode) {
    /// Dobby 指令级前置插桩（支持地址、C 符号、ObjC 方法、Module+0xOffset）。
    IRDHookModeInstrument = 0,
    /// fishhook GOT/桩重绑定（按调用方模块过滤外部符号，不改 __TEXT 代码页）。
    IRDHookModeRebind     = 1,
};

@interface IRDHookRequest : NSObject
@property (nonatomic) IRDHookMode mode;
/// 目标表达式：instrument 支持地址 / C 符号 / ObjC 方法 / Module+0xOffset；rebind 为符号名（如 @"free"）。
@property (nonatomic, copy) NSString *targetExpression;
/// 可选：仅监控来自该调用方模块的调用（rebind 在绑定表过滤，instrument 按 lr 范围过滤）。
@property (nonatomic, copy, nullable) NSString *callerModule;
/// 可选：字符串特征匹配列表，格式 @"x0:substr"（进程内 rex_exceptor 防崩匹配）。
@property (nonatomic, copy, nullable) NSArray<NSString *> *matchStrings;
/// 可选：十六进制字节匹配列表，格式 @"x0:deadbeef"。
@property (nonatomic, copy, nullable) NSArray<NSString *> *matchHexes;
/// 可选：寄存器精确匹配列表，格式 @"x1=0x10"。
@property (nonatomic, copy, nullable) NSArray<NSString *> *matchRegs;
/// 可选：命中时实时改写寄存器列表，格式 @"x0=0x1"。
@property (nonatomic, copy, nullable) NSArray<NSString *> *setRegs;
/// 可选：命中时转储寄存器指向内存列表，格式 @"x0:64"。
@property (nonatomic, copy, nullable) NSArray<NSString *> *dumpSpecs;
@property (nonatomic) BOOL captureRegs;
@property (nonatomic) NSUInteger backtraceDepth;
@property (nonatomic) NSUInteger maxCount;
@property (nonatomic) NSTimeInterval durationSeconds;
@property (nonatomic) IRDImageLoadMode loadMode;

+ (instancetype)defaultRequest;
@end

@interface IRDHookEvent : NSObject
@property (nonatomic, readonly) uint64_t hookID;
@property (nonatomic, readonly) uint64_t hitIndex;
@property (nonatomic, readonly) double timestamp;
@property (nonatomic, copy, readonly) NSString *tid;
@property (nonatomic, copy, readonly) NSString *pc;
@property (nonatomic, copy, readonly) NSString *lr;
@property (nonatomic, copy, readonly) NSString *symbol;
@property (nonatomic, copy, readonly, nullable) NSDictionary<NSString *, NSString *> *registers;
@property (nonatomic, copy, readonly, nullable) NSArray<NSDictionary<NSString *, id> *> *backtrace;
@property (nonatomic, copy, readonly, nullable) NSArray<NSDictionary<NSString *, id> *> *dumps;

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
- (NSString *)formattedDescription;
@end

@interface IRDHookSummary : NSObject
@property (nonatomic, readonly) uint64_t hookID;
@property (nonatomic, copy, readonly) NSString *mode;
@property (nonatomic, copy, readonly) NSString *address;
@property (nonatomic, copy, readonly) NSString *symbol;
@property (nonatomic, readonly) uint64_t hitCount;
@property (nonatomic, copy, readonly) NSString *stopReason; // completed | timeout | interrupted
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDHookToken : NSObject
@property (nonatomic, readonly) uint64_t hookID;
@property (nonatomic, copy, readonly) NSString *mode;
@property (nonatomic, copy, readonly) NSString *address;
@property (nonatomic, copy, readonly) NSString *symbol;
@property (nonatomic, readonly, getter=isActive) BOOL active;
- (void)stop;
@end

@interface IRDCodePatchResult : NSObject
@property (nonatomic, copy, readonly) NSString *patchID;
@property (nonatomic, copy, readonly) NSString *address;
@property (nonatomic, copy, readonly) NSString *symbol;
@property (nonatomic, copy, readonly) NSString *originalHex;
@property (nonatomic, copy, readonly) NSString *patchedHex;
@property (nonatomic, readonly) NSUInteger byteCount;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
- (NSString *)formattedDescription;
@end

@interface IRDDebugSession (Hook)

/// 异步安装 Hook（返回 IRDHookToken，可由调用方调用 stop 或随会话关闭自动卸载）。
- (nullable IRDHookToken *)installHookWithRequest:(IRDHookRequest *)request
                                          onEvent:(void (^)(IRDHookEvent *event))eventHandler
                                            error:(NSError * _Nullable * _Nullable)error;

/// 阻塞运行 Hook 直到达到 maxCount、durationSeconds 超时或 shouldStop 返回 YES（结束时自动卸载）。
- (nullable IRDHookSummary *)runHookWithRequest:(IRDHookRequest *)request
                                        onArmed:(void (^ _Nullable)(IRDHookToken *token))armedHandler
                                        onEvent:(void (^)(IRDHookEvent *event))eventHandler
                                     shouldStop:(BOOL (^ _Nullable)(void))shouldStop
                                          error:(NSError * _Nullable * _Nullable)error;

/// 运行时代码热补丁（基于 IREX rex_dobby_code_patch，自动备份原始字节）。
- (nullable IRDCodePatchResult *)patchCodeAtTarget:(NSString *)targetExpression
                                          hexBytes:(NSString *)hexBytes
                               restoreOnDisconnect:(BOOL)restoreOnDisconnect
                                             error:(NSError * _Nullable * _Nullable)error;

/// 还原指定 patchID 的原始指令字节。
- (BOOL)restoreCodePatch:(NSString *)patchID
                   error:(NSError * _Nullable * _Nullable)error;

@end

NS_ASSUME_NONNULL_END
