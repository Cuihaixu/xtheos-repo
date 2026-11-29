//
//  IRObjectScan.h — 目标对象扫描(IRSession 分类)(L1)
//
//  按类名在目标堆里枚举活实例(活块枚举 + isa 比对,跳僵尸块)。
//  纯【内存扫描】:不发远程调用、不需 worker,可在 worker 作用域外调(与内存原语同类)。
//  枚举出的 `IRObject` 为 `Weak` 持有(借用,可悬垂);要留存自行 `-strongReference`。
//

#import <IRemoteKit/IRSession.h>
#import <IRemoteKit/IRClassReference.h>   // id<IRClassReference>:类名 / 类对象统一输入

NS_ASSUME_NONNULL_BEGIN

@class IRObject;

/// 反向引用持有者类型。
typedef NS_ENUM(NSInteger, IRReferenceKind) {
    /// 合法 ObjC 对象持有(含 `ownerObject`、`ownerClassName`、`ivarName`)。
    IRReferenceKindObjCObject = 0,
    /// 非 ObjC 普通堆块持有(含 `ownerAddress`、`ownerSize`、`offset`)。
    IRReferenceKindHeapBlock  = 1,
    /// 非共享缓存镜像 `__DATA`/`__DATA_DIRTY`/`__DATA_CONST` 全局区持有(含 `moduleName`、`sectionName`、`symbolName`)。
    IRReferenceKindGlobalData = 2,
};

/// 反向引用扫描配置。
@interface IRReferenceScanOptions : NSObject <NSCopying>

/// 默认配置:includeNonObjCHeapBlocks=YES, includeGlobalData=YES, skipSelfReferences=YES, maxResults=256。
+ (instancetype)defaultOptions;

/// 是否包含非 ObjC 普通堆块命中(默认 `YES`;设为 `NO` 仅返回 ObjC 对象及全局区)。
@property (nonatomic) BOOL includeNonObjCHeapBlocks;
/// 是否同时扫描非共享缓存镜像的 `__DATA`/`__DATA_DIRTY`/`__DATA_CONST` 全局区(默认 `YES`)。
@property (nonatomic) BOOL includeGlobalData;
/// 是否跳过自引用(`ownerAddress == targetAddress`,默认 `YES`)。
@property (nonatomic) BOOL skipSelfReferences;
/// 最多返回条数(默认 `256`;传 `0` 使用默认值)。
@property (nonatomic) NSUInteger maxResults;

@end

/// 单条反向引用命中描述。
@interface IRReferenceInfo : NSObject

/// 持有者类型。
@property (nonatomic, readonly) IRReferenceKind kind;
/// 存放目标指针的 8 字节对齐槽位地址。
@property (nonatomic, readonly) IRRemoteAddress slotAddress;
/// 持有者基址(ObjC 对象地址 / 堆块基址 / 模块基址)。
@property (nonatomic, readonly) IRRemoteAddress ownerAddress;
/// 槽位相对持有者基址的字节偏移(`slotAddress - ownerAddress`)。
@property (nonatomic, readonly) uint64_t offset;
/// 持有者块大小(堆块/对象实例大小或全局段大小)。
@property (nonatomic, readonly) uint64_t ownerSize;

/// 仅 `IRReferenceKindObjCObject` 非空:持有者对象句柄(`Weak` 借用)。
@property (nonatomic, readonly, nullable) __kindof IRObject *ownerObject;
/// 仅 `IRReferenceKindObjCObject` 非空:持有者类名。
@property (nonatomic, readonly, copy, nullable) NSString *ownerClassName;
/// 仅 `IRReferenceKindObjCObject` 可能非空:按 `offset` 沿继承链反查命中的 ivar 名(落在集合存储/动态区时为 `nil`)。
@property (nonatomic, readonly, copy, nullable) NSString *ivarName;

/// 仅 `IRReferenceKindGlobalData` 非空:所属非共享缓存镜像名。
@property (nonatomic, readonly, copy, nullable) NSString *moduleName;
/// 仅 `IRReferenceKindGlobalData` 可能非空:所属节名(如 `__bss`/`__data`)。
@property (nonatomic, readonly, copy, nullable) NSString *sectionName;
/// 仅 `IRReferenceKindGlobalData` 可能非空:命中的全局符号名。
@property (nonatomic, readonly, copy, nullable) NSString *symbolName;

@end

/// `IRSession` 分类:按类名在目标堆枚举活实例(纯内存扫描,免 worker)。
@interface IRSession (IRObjectScan)

/// 枚举某类的活实例:**每找到一个回调一次**;把 `*stop` 置 `YES` 可提前结束。
/// - Parameters:
///   - className: 目标类名
///   - block: 每个实例回调一次——`object` 为实例句柄(`Weak`),`stop` 置 `YES` 提前停
- (void)enumerateInstancesOfClass:(NSString *)className
                       usingBlock:(void (^)(__kindof IRObject *object, BOOL *stop))block;

/// 某类的第一个活实例(枚举取首个即停)。
/// - Parameter className: 目标类名
/// - Returns: 实例句柄;无实例返回 `nil`
- (nullable __kindof IRObject *)firstInstanceOfClass:(NSString *)className;

/// 某类的所有活实例(枚举收集)。纯内存、免 worker,自动包含运行时动态子类(如 KVO `NSKVONotifying_*`)。
/// - Parameter className: 目标类名
/// - Returns: 实例句柄数组(可空)
- (NSArray<__kindof IRObject *> *)instancesOfClass:(NSString *)className;

#pragma mark - 多类一次遍历(走一遍堆认多个确切类)

/// 一次遍历堆枚举**多个类**的活实例:**每找到一个回调一次**,带回它属于输入里的**哪个类引用**。
/// 比逐类各走一遍堆省:只扫一遍、isa 比对走类地址集合、size 桶取并集仍过滤。
/// 编译期静态子类不自动计入;**运行时动态子类**(如 KVO `NSKVONotifying_*` / Aspects / RAC 等,通过 `class_rw_t`
/// `firstSubclass` 链表纯内存自动展开)默认自动包含并归并到原类下(若调用方同时显式传入动态类则显式项优先),免 worker。
/// - Parameters:
///   - classes: 类引用数组,元素可为 `NSString`(类名,走 `classNamed:` 解析)或 `IRObject`(类对象,直接取 `.addr`);
///              解析不到 / 重复的类自动跳过
///   - block: 每个实例回调一次——`cls` 为命中的那个**输入引用**(好对号),`object` 为实例句柄(`Weak`),`stop` 置 `YES` 提前停
- (void)enumerateInstancesOfClasses:(NSArray<id<IRClassReference>> *)classes
                         usingBlock:(void (^)(id<IRClassReference> cls, __kindof IRObject *object, BOOL *stop))block;

/// 一次遍历堆枚举多个类的活实例,按**类名**分好(运行时动态子类自动归并到原类名下)。
/// - Parameter classes: 类引用数组(同上;`NSString` 直接作名,`IRObject` 读一次 `className` 作名)
/// - Returns: `{类名: [实例句柄…]}`;某类无实例则不出现在字典里
- (NSDictionary<NSString *, NSArray<__kindof IRObject *> *> *)instancesOfClasses:(NSArray<id<IRClassReference>> *)classes;

#pragma mark - 反向引用扫描(查找谁持有某地址,纯内存免 worker)

/// 跨进程反向引用扫描:枚举目标进程中所有持有 `targetAddress` 的对象、堆块与全局区槽位(纯内存读,免 worker)。
/// - Parameters:
///   - targetAddress: 目标对象或内存地址(自动剥除 arm64e PAC/TBI 高位)
///   - options: 扫描配置(传 `nil` 使用 `[IRReferenceScanOptions defaultOptions]`)
///   - block: 每条命中回调一次,置 `*stop = YES` 可提前结束
- (void)enumerateReferencesToAddress:(IRRemoteAddress)targetAddress
                             options:(nullable IRReferenceScanOptions *)options
                          usingBlock:(void (^)(IRReferenceInfo *ref, BOOL *stop))block;

/// 便捷收集版:返回所有命中的 `IRReferenceInfo` 数组(受 `options.maxResults` 上限约束)。
- (NSArray<IRReferenceInfo *> *)referencesToAddress:(IRRemoteAddress)targetAddress
                                            options:(nullable IRReferenceScanOptions *)options;

@end

NS_ASSUME_NONNULL_END
