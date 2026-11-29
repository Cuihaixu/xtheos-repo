//
//  IRDDebugSession+Disasm.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDDisasmRequest : NSObject
/// -a / --address：反汇编包含该地址的函数并标记箭头（支持 0x... 或 Module+0xOffset）
@property (nonatomic, copy, nullable) NSString *addressExpr;
/// -s / --start-address 或位置参数：从精确起始地址开始反汇编
@property (nonatomic, copy, nullable) NSString *startExpr;
/// -e / --end-address：配合 -s 指定结束地址（不包含 end 本身）
@property (nonatomic, copy, nullable) NSString *endExpr;
/// -n / --name：按 C 符号名或 ObjC 方法名（-[Cls sel:] / +[Cls sel:]）反汇编
@property (nonatomic, copy, nullable) NSString *symbolName;
/// -p / --pc：反汇编指定线程当前 pc 附近指令
@property (nonatomic) BOOL aroundPC;
/// -f / --frame：反汇编指定线程当前 pc 所在完整函数
@property (nonatomic) BOOL currentFrame;
/// -T / --thread：配合 -p/-f 指定目标线程（默认 main，支持 1..N/#1..#N/0xTID）
@property (nonatomic, copy, nullable) NSString *threadSpec;
/// -i / --image：配合未加 slide 的 IDA 静态地址或偏移
@property (nonatomic, copy, nullable) NSString *imageName;
/// -c / --count：指令条数（0 = 自动：-s/-p 默认 20，-a/-n/-f 最多 64 且遇 ret 停止）
@property (nonatomic) NSUInteger count;
/// -b / --bytes：显示原始机器码字节
@property (nonatomic) BOOL showBytes;
/// -r / --raw：纯净原始反汇编，不附带分支符号注释与函数头
@property (nonatomic) BOOL rawMode;
/// --force：放开大函数 512 条指令上限（最高 4096 条）
@property (nonatomic) BOOL force;
+ (instancetype)defaultRequest;
@end

@interface IRDDisasmInstruction : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly) uint64_t unslidAddress;
@property (nonatomic, readonly) uint32_t rawInsn;
@property (nonatomic, readonly, copy) NSString *mnemonic;
@property (nonatomic, readonly, copy) NSString *operands;
@property (nonatomic, readonly, copy, nullable) NSString *comment;
@property (nonatomic, readonly) BOOL isHighlighted;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDDisasmResult : NSObject
@property (nonatomic, readonly) uint64_t startAddress;
@property (nonatomic, readonly) uint64_t highlightAddress;
@property (nonatomic, readonly, copy, nullable) NSString *moduleName;
@property (nonatomic, readonly, copy, nullable) NSString *symbolName;
@property (nonatomic, readonly) uint64_t symbolAddress;
@property (nonatomic, readonly, copy) NSArray<IRDDisasmInstruction *> *instructions;
- (NSString *)formattedDescriptionShowingBytes:(BOOL)showBytes;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDDebugSession (Disasm)

- (nullable IRDDisasmResult *)disassembleWithRequest:(IRDDisasmRequest *)request
                                               error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
