//
//  IRDDebugSession+Breakpoint.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, IRDBreakpointAction) {
    IRDBreakpointActionContinue = 0,
    IRDBreakpointActionStop     = 1,
};

@interface IRDBreakpointRequest : NSObject
/// 位置参数：自动识别 0x... / Module+0xOffset / C 符号 / -[Cls sel:] / +[Cls sel:]
@property (nonatomic, copy, nullable) NSString *targetExpr;
/// -a / --address：显式地址或 Module+0xOffset
@property (nonatomic, copy, nullable) NSString *addressExpr;
/// -n / --name：显式 C 符号名或 ObjC 方法名
@property (nonatomic, copy, nullable) NSString *symbolName;
/// -i / --image：配合未加 slide 的 IDA 静态地址或限定模块
@property (nonatomic, copy, nullable) NSString *imageName;
/// -T / --thread：all（默认）| main | 序号 | 0xTID
@property (nonatomic, copy, nullable) NSString *threadSpec;
/// --from / --caller-image：按调用者所在模块过滤（检查 lr 返回地址，支持逗号分隔多个模块）
@property (nonatomic, copy, nullable) NSString *callerImageSpec;
/// --skip：跳过前 N 次命中
@property (nonatomic) NSUInteger skipCount;
/// -c / --count：命中 N 次后自动撤点停止（0=不限）
@property (nonatomic) NSUInteger maxHits;
/// --regs：采集并展示寄存器快照（x0..x7/fp/lr/sp/pc）
@property (nonatomic) BOOL includeRegisters;
/// --bt：命中时回溯调用栈帧数（默认 8，0=关闭）
@property (nonatomic) NSUInteger backtraceDepth;
+ (instancetype)defaultRequest;
@end

@interface IRDBreakpointEvent : NSObject
@property (nonatomic, readonly) NSUInteger hitIndex;
@property (nonatomic, readonly) NSTimeInterval timestamp;
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly) uint64_t pc;
@property (nonatomic, readonly) uint64_t threadID;
@property (nonatomic, readonly, copy, nullable) NSString *symbolSummary;
@property (nonatomic, readonly, copy, nullable) NSDictionary<NSString *, NSString *> *registers;
@property (nonatomic, readonly, copy, nullable) NSArray<NSDictionary<NSString *, id> *> *backtrace;
- (NSString *)formattedDescriptionShowingRegs:(BOOL)showRegs;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDBreakpointToken : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly, copy, nullable) NSString *symbolSummary;
@property (nonatomic, readonly) int hardwareSlot;
@property (nonatomic, readonly) NSUInteger armedThreadCount;
@property (nonatomic, readonly, getter=isActive) BOOL active;
- (void)stop;
@end

@interface IRDDebugSession (Breakpoint)

- (nullable IRDBreakpointToken *)addBreakpointWithRequest:(IRDBreakpointRequest *)request
                                                  onEvent:(IRDBreakpointAction (^)(IRDBreakpointEvent *event))onEvent
                                                    error:(NSError **)error;

- (void)removeAllBreakpoints;

@end

NS_ASSUME_NONNULL_END
