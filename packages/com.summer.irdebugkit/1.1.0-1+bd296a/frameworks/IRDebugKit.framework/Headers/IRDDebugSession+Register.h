//
//  IRDDebugSession+Register.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDRegisterReadRequest : NSObject
/// -T / --thread：目标线程（默认 main，支持 1..N / #1..#N / 0xTID）
@property (nonatomic, copy, nullable) NSString *threadSpec;
/// 可选：指定要读取的寄存器名列表（空=全部通用寄存器）
@property (nonatomic, copy, nullable) NSArray<NSString *> *registerNames;
/// -a / --all：同时包含浮点/NEON 寄存器组（v0..v31）
@property (nonatomic) BOOL includeAllSets;
/// -f / --format：x(hex，默认) | u(uint) | d(int) | f(float/double) | s(按指针解引用 C 字符串)
@property (nonatomic, copy, nullable) NSString *format;
/// --raw：不附带符号/OC 类名/C 字符串智能注解
@property (nonatomic) BOOL rawMode;
+ (instancetype)defaultRequest;
@end

@interface IRDRegisterReadResult : NSObject
@property (nonatomic, readonly) NSUInteger threadIndex;
@property (nonatomic, readonly) uint64_t threadID;
@property (nonatomic, readonly, copy) NSString *threadState;
@property (nonatomic, readonly) BOOL suspended;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *registers;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDRegisterWriteRequest : NSObject
/// -T / --thread：目标线程（默认 main）
@property (nonatomic, copy, nullable) NSString *threadSpec;
/// 寄存器名（x0..x28 / w0..w28 / fp / lr / sp / pc / cpsr / v0..v31 / d0..d31 / s0..s31）
@property (nonatomic, copy) NSString *registerName;
/// 新值字符串（如 0x1234 / -1 / 3.14）
@property (nonatomic, copy) NSString *valueExpr;
/// -f / --format：x(默认自动识别) | u | d | f
@property (nonatomic, copy, nullable) NSString *format;
+ (instancetype)defaultRequestWithRegister:(NSString *)regName value:(NSString *)valueExpr;
@end

@interface IRDRegisterWriteResult : NSObject
@property (nonatomic, readonly) NSUInteger threadIndex;
@property (nonatomic, readonly) uint64_t threadID;
@property (nonatomic, readonly, copy) NSString *registerName;
@property (nonatomic, readonly) uint64_t oldValue;
@property (nonatomic, readonly) uint64_t newValue;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDDebugSession (Register)

- (nullable IRDRegisterReadResult *)readRegistersWithRequest:(IRDRegisterReadRequest *)request
                                                       error:(NSError **)error;

- (nullable IRDRegisterWriteResult *)writeRegisterWithRequest:(IRDRegisterWriteRequest *)request
                                                        error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
