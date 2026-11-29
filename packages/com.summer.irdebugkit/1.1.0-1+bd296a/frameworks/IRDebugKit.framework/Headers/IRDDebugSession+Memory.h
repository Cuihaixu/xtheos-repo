//
//  IRDDebugSession+Memory.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDMemoryReadRequest : NSObject
/// 起始地址表达式（支持 0x... / 十进制 / Module+0xOffset）
@property (nonatomic, copy, nullable) NSString *startExpr;
/// 可选：结束地址表达式（读取 [start, end) 区间）
@property (nonatomic, copy, nullable) NSString *endExpr;
/// 输出格式：Y(bytes+ASCII，默认) | x(hex) | u(uint) | d(int) | f(float/double) | c(char) | s(C string) | i(ARM64 反汇编) | A/a(地址+符号)
@property (nonatomic, copy, nullable) NSString *format;
/// 单个元素字节宽度（0=按格式自动；支持 1 / 2 / 4 / 8）
@property (nonatomic) NSUInteger size;
/// 读取元素个数（0=自动）
@property (nonatomic) NSUInteger count;
/// 每行显示元素个数（0=自动）
@property (nonatomic) NSUInteger numPerLine;
/// GDB 简写格式（如 16gx / 32bx / 8a / 10i / s）
@property (nonatomic, copy, nullable) NSString *gdbFormat;
/// 输出文件路径（可选）
@property (nonatomic, copy, nullable) NSString *outfile;
/// 配合 outfile 以原始二进制写入
@property (nonatomic) BOOL binary;
/// 追加写入 outfile
@property (nonatomic) BOOL appendOutfile;
/// 绕过单次 1MB 安全上限（最高 64MB）
@property (nonatomic) BOOL force;
+ (instancetype)defaultRequest;
@end

@interface IRDMemoryReadResult : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly) NSUInteger byteCount;
@property (nonatomic, readonly) NSData *data;
@property (nonatomic, readonly, copy) NSString *format;
@property (nonatomic, readonly) NSUInteger itemSize;
@property (nonatomic, readonly) NSUInteger itemCount;
@property (nonatomic, readonly, copy) NSString *formattedText;
@property (nonatomic, readonly, copy, nullable) NSString *writtenOutfile;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDMemoryWriteRequest : NSObject
/// 目标地址表达式（支持 0x... / Module+0xOffset）
@property (nonatomic, copy, nullable) NSString *addressExpr;
/// 待写入值列表
@property (nonatomic, copy, nullable) NSArray<NSString *> *values;
/// 值格式：x(hex，默认) | u(uint) | d(int) | f(float/double) | s(UTF-8 字符串) | b(原始十六进制字节流)
@property (nonatomic, copy, nullable) NSString *format;
/// 每个值的字节宽度（1 / 2 / 4 / 8，默认 1）；配合 infile 时为最大写入字节数（0=文件余量）
@property (nonatomic) NSUInteger size;
/// 从本地文件读取字节写入
@property (nonatomic, copy, nullable) NSString *infile;
/// 配合 infile 的文件起始偏移
@property (nonatomic) NSUInteger fileOffset;
/// 目标页不可写时临时修改页保护为可写（含 COW），写完恢复原权限
@property (nonatomic) BOOL force;
+ (instancetype)defaultRequest;
@end

@interface IRDMemoryWriteResult : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly) NSUInteger bytesWritten;
@property (nonatomic, readonly) NSData *writtenData;
@property (nonatomic, readonly) BOOL protectionPatched;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDMemoryRegion : NSObject
@property (nonatomic, readonly) uint64_t startAddress;
@property (nonatomic, readonly) uint64_t endAddress;
@property (nonatomic, readonly) uint64_t size;
@property (nonatomic, readonly, copy) NSString *protection;
@property (nonatomic, readonly, copy) NSString *maxProtection;
@property (nonatomic, readonly) uint32_t userTag;
@property (nonatomic, readonly, copy) NSString *tagName;
@property (nonatomic, readonly, copy, nullable) NSString *moduleName;
@property (nonatomic, readonly, copy) NSString *formattedLine;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDMemoryRegionResult : NSObject
@property (nonatomic, readonly, copy) NSArray<IRDMemoryRegion *> *regions;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDMemoryFindRequest : NSObject
/// 搜索起始地址
@property (nonatomic, copy, nullable) NSString *startExpr;
/// 搜索结束地址
@property (nonatomic, copy, nullable) NSString *endExpr;
/// 按 UTF-8 字符串搜索（-s / --string）
@property (nonatomic, copy, nullable) NSString *stringPattern;
/// 按十六进制字节/数值搜索（-e / --expression 或 -x / --hex，如 "1f 20 03 d5" 或 "0xdeadbeef"）
@property (nonatomic, copy, nullable) NSString *hexPattern;
/// 最大命中次数（默认 1；0=不限，上限 1000）
@property (nonatomic) NSUInteger maxCount;
/// 命中预览的起始偏移（-o / --dump-offset，默认 0）
@property (nonatomic) NSInteger dumpOffset;
/// 命中预览字节数（默认 32）
@property (nonatomic) NSUInteger dumpLength;
+ (instancetype)defaultRequest;
@end

@interface IRDMemoryFindMatch : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly) uint64_t dumpAddress;
@property (nonatomic, readonly, copy) NSString *dumpText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDMemoryFindResult : NSObject
@property (nonatomic, readonly) uint64_t startAddress;
@property (nonatomic, readonly) uint64_t endAddress;
@property (nonatomic, readonly) NSData *pattern;
@property (nonatomic, readonly, copy) NSArray<IRDMemoryFindMatch *> *matches;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDMemoryMonitorStats : NSObject
@property (nonatomic, readonly, getter=isHeapEnabled) BOOL heapEnabled;
@property (nonatomic, readonly) NSUInteger heapDepth;
@property (nonatomic, readonly, getter=isVMEnabled) BOOL vmEnabled;
@property (nonatomic, readonly) NSUInteger vmDepth;
@property (nonatomic, readonly, copy, nullable) NSDictionary<NSString *, id> *heapStats;
@property (nonatomic, readonly, copy, nullable) NSDictionary<NSString *, id> *vmStats;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDMemoryLookupResult : NSObject
@property (nonatomic, readonly) uint64_t address;
/// 归属类型: @"image" | @"stack" | @"heap" | @"vm" | @"unknown"
@property (nonatomic, readonly, copy) NSString *kind;
@property (nonatomic, readonly) uint64_t baseAddress;
@property (nonatomic, readonly) uint64_t size;
@property (nonatomic, readonly) uint64_t offset;
/// 若来自堆/VM 监控且该块在监控开启前已存在则为 YES。
@property (nonatomic, readonly, getter=isPreEnable) BOOL preEnable;
/// 是否使用了进程内 L2 堆/VM 监控数据。
@property (nonatomic, readonly) BOOL usedHeapMonitor;
@property (nonatomic, readonly, copy) NSString *summary;
@property (nonatomic, readonly, copy, nullable) NSArray<NSDictionary<NSString *, id> *> *allocationStack;
@property (nonatomic, readonly, nullable) IRDMemoryRegion *region;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDDebugSession (Memory)

- (nullable IRDMemoryReadResult *)readMemoryWithRequest:(IRDMemoryReadRequest *)request
                                                  error:(NSError **)error;

- (nullable IRDMemoryWriteResult *)writeMemoryWithRequest:(IRDMemoryWriteRequest *)request
                                                    error:(NSError **)error;

- (nullable IRDMemoryRegionResult *)memoryRegionAtAddressExpr:(nullable NSString *)addressExpr
                                                          all:(BOOL)all
                                                        error:(NSError **)error;

- (nullable IRDMemoryFindResult *)findMemoryWithRequest:(IRDMemoryFindRequest *)request
                                                  error:(NSError **)error;

/// 显式开启 L2 堆（及可选 VM）开辟调用栈监控（按需加载 IRDebugAgent 调用 IREX rex_memory_heap_monitor_enable）。
- (nullable IRDMemoryMonitorStats *)enableMemoryMonitorWithDepth:(NSUInteger)depth
                                                       includeVM:(BOOL)includeVM
                                                           error:(NSError **)error;

/// 查询目标进程当前的 L2 堆/VM 分配监控统计信息（未加载 Agent 时不主动注入）。
- (nullable IRDMemoryMonitorStats *)memoryMonitorStatsWithError:(NSError **)error;

/// 查询任意内存地址的归属（默认 L1 零注入：镜像/栈/VM；若目标进程已开启 L2 堆监控则自动附带堆块与开辟调用栈）。
/// @param requireHeapMonitor YES 时强制要求已开启堆监控（未开启则返回明确提示，不隐式注入）。
- (nullable IRDMemoryLookupResult *)lookupMemoryAddress:(NSString *)addressExpr
                                     requireHeapMonitor:(BOOL)requireHeapMonitor
                                                  error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
