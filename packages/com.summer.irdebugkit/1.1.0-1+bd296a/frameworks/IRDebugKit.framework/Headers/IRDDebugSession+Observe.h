//
//  IRDDebugSession+Observe.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_OPTIONS(NSUInteger, IRDWatchAccess) {
    IRDWatchAccessRead      = 1 << 0,
    IRDWatchAccessWrite     = 1 << 1,
    IRDWatchAccessReadWrite = IRDWatchAccessRead | IRDWatchAccessWrite,
};

typedef NS_ENUM(NSInteger, IRDWatchBackend) {
    IRDWatchBackendAuto      = 0,
    IRDWatchBackendHardware  = 1,
    IRDWatchBackendGuardPage = 2,
};

typedef NS_ENUM(NSInteger, IRDWatchAction) {
    IRDWatchActionContinue = 0,
    IRDWatchActionStop     = 1,
};

@interface IRDWatchRequest : NSObject
@property (nonatomic) uint64_t address;
@property (nonatomic) size_t length;
@property (nonatomic) IRDWatchAccess access;
@property (nonatomic) IRDWatchBackend backend;
@property (nonatomic, copy, nullable) NSString *threadSpec;
@property (nonatomic) NSUInteger skipCount;
@property (nonatomic) NSUInteger maxHits;
@property (nonatomic) BOOL onlyChanged;
@property (nonatomic, copy, nullable) NSString *matchFilter;
@property (nonatomic) NSUInteger backtraceDepth;
@property (nonatomic) BOOL includeRegisters;
@property (nonatomic) NSUInteger memoryDumpBytes;
+ (instancetype)defaultRequest;
@end

@interface IRDWatchEvent : NSObject
@property (nonatomic, readonly) NSUInteger hitIndex;
@property (nonatomic, readonly) NSDate *timestamp;
@property (nonatomic, readonly) NSTimeInterval elapsedSeconds;
@property (nonatomic, readonly) IRDWatchAccess access;
@property (nonatomic, readonly) uint64_t dataAddress;
@property (nonatomic, readonly) size_t length;
@property (nonatomic, readonly) uint64_t oldValue;
@property (nonatomic, readonly) uint64_t newValue;
@property (nonatomic, readonly, copy) NSString *previousValueSummary;
@property (nonatomic, readonly, copy) NSString *currentValueSummary;
@property (nonatomic, readonly) uint64_t threadId;
@property (nonatomic, readonly, copy, nullable) NSString *threadName;
@property (nonatomic, readonly) uint64_t pc;
@property (nonatomic, readonly) uint64_t lr;
@property (nonatomic, readonly) uint64_t fp;
@property (nonatomic, readonly) uint64_t sp;
@property (nonatomic, readonly, copy) NSString *pcSummary;
@property (nonatomic, readonly) uint64_t memoryDumpBase;
@property (nonatomic, readonly, copy, nullable) NSString *memoryDumpText;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *backtrace;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *registers;
- (NSString *)formattedDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDWatchToken : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly) size_t length;
@property (nonatomic, readonly, copy) NSString *backendUsedName;
@property (nonatomic, readonly) BOOL coversAllThreads;
@property (nonatomic, readonly) BOOL exactRange;
@property (nonatomic, readonly, getter=isActive) BOOL active;
@property (nonatomic, readonly) NSUInteger matchedHits;
- (void)stop;
@end

@interface IRDDebugSession (Observe)

/// 解析观察目标：仅传 address 时原样返回；同时传 keyPath 时按对象 ivar 路径解出字段内存地址与字节宽度。
- (BOOL)resolveWatchTargetAddress:(uint64_t)address
                          keyPath:(nullable NSString *)keyPath
                       outAddress:(uint64_t *)outAddress
                        outLength:(size_t * _Nullable)outLength
                            error:(NSError **)error;

/// 武装一个数据观察点。回调在监听线程同步触发（触发线程冻结中），返回 Stop 则自动停止观察点。
- (nullable IRDWatchToken *)addWatchWithRequest:(IRDWatchRequest *)request
                                        onEvent:(IRDWatchAction (^)(IRDWatchEvent *event))handler
                                          error:(NSError **)error;

/// 撤销当前会话上全部已注册的观察点。
- (void)removeAllWatches;

@end

NS_ASSUME_NONNULL_END
