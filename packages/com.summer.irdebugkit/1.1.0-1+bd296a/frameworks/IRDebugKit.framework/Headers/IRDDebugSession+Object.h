//
//  IRDDebugSession+Object.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDClassChainResult : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly, copy) NSString *className;
@property (nonatomic, readonly, copy) NSArray<NSString *> *chain;
@property (nonatomic, readonly, copy) NSString *rawText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDIvarListResult : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly, copy) NSString *className;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *ivars;
@property (nonatomic, readonly, copy) NSString *rawText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDIvarPathResult : NSObject
@property (nonatomic, readonly) uint64_t rootAddress;
@property (nonatomic, readonly, copy) NSString *keyPath;
@property (nonatomic, readonly) uint64_t ownerAddress;
@property (nonatomic, readonly, copy) NSString *ownerClassName;
@property (nonatomic, readonly, copy) NSString *ivarName;
@property (nonatomic, readonly, copy) NSString *definingClass;
@property (nonatomic, readonly, copy) NSString *typeEncoding;
@property (nonatomic, readonly) NSInteger offset;
@property (nonatomic, readonly) NSUInteger size;
@property (nonatomic, readonly) uint64_t ivarAddress;
@property (nonatomic, readonly, copy) NSString *valueSummary;
@property (nonatomic, readonly) BOOL isObjectType;
@property (nonatomic, readonly) uint64_t objectAddress;
- (NSString *)formattedDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDClassDumpRequest : NSObject
@property (nonatomic, copy, nullable) NSString *classQuery;
@property (nonatomic, copy, nullable) NSString *imageSpec;
@property (nonatomic, copy, nullable) NSString *scope;
@property (nonatomic, copy, nullable) NSString *cacheSource;
@property (nonatomic) BOOL includeAllImages;
@property (nonatomic, copy, nullable) NSString *filter;
@property (nonatomic, copy, nullable) NSString *regex;
@property (nonatomic, copy, nullable) NSString *excludeRegex;
@property (nonatomic, copy, nullable) NSString *subclassesOf;
@property (nonatomic, copy, nullable) NSString *outputPath;
@property (nonatomic) BOOL listOnly;
@property (nonatomic) BOOL includeSuperclasses;
@property (nonatomic) NSInteger depsDepth;
@property (nonatomic) BOOL force;
@property (nonatomic) BOOL sort;
@property (nonatomic) BOOL showIvars;
@property (nonatomic) BOOL showProperties;
@property (nonatomic) BOOL showMethods;
@property (nonatomic) BOOL showAddresses;
@property (nonatomic) BOOL useRuntime;
@property (nonatomic) BOOL colorize;
@property (nonatomic) BOOL jsonMode;
+ (instancetype)defaultRequest;
@end

@interface IRDClassDumpResult : NSObject
@property (nonatomic, readonly, copy) NSString *textOutput;
@property (nonatomic, readonly, nullable) id jsonPayload;
@end

@interface IRDObjChooseRequest : NSObject
/// 目标类名（如 UIWindow / Sileo.TabBarController）
@property (nonatomic, copy) NSString *className;
/// -c / --count：最多返回实例数（默认 20，上限 500）
@property (nonatomic) NSUInteger maxCount;
/// --subclasses：连同应用模块内的所有子类实例一并查找
@property (nonatomic) BOOL includeSubclasses;
/// --ivar：按 ivar 路径预览或筛选（如 "_title" 或 "_title=Featured"）
@property (nonatomic, copy, nullable) NSString *ivarSpec;
/// -O / --desc：附带单行 -description 摘要
@property (nonatomic) BOOL includeDescription;
/// --count-only：仅统计存活实例数，不列地址明细
@property (nonatomic) BOOL countOnly;
+ (instancetype)defaultRequestWithClassName:(NSString *)className;
@end

@interface IRDObjChooseItem : NSObject
@property (nonatomic, readonly) NSUInteger index;
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly, copy) NSString *className;
@property (nonatomic, readonly, copy, nullable) NSString *ivarName;
@property (nonatomic, readonly, copy, nullable) NSString *ivarSummary;
@property (nonatomic, readonly, copy, nullable) NSString *objectDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDObjChooseResult : NSObject
@property (nonatomic, readonly, copy) NSString *queryClassName;
@property (nonatomic, readonly) uint64_t classAddress;
@property (nonatomic, readonly) BOOL includeSubclasses;
@property (nonatomic, readonly) BOOL countOnly;
@property (nonatomic, readonly) NSUInteger limit;
@property (nonatomic, readonly) NSUInteger totalMatched;
@property (nonatomic, readonly) NSUInteger scannedClassCount;
@property (nonatomic, readonly, copy) NSArray<IRDObjChooseItem *> *items;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDObjMethodsRequest : NSObject
/// 类名或对象/类地址（如 Sileo.TabBarController 或 0x104c0a400）
@property (nonatomic, copy) NSString *target;
/// -f / --filter：按方法名或签名模糊过滤（忽略大小写）
@property (nonatomic, copy, nullable) NSString *filter;
/// --super：沿继承链展开父类方法（默认仅本类）
@property (nonatomic) BOOL includeSuperclasses;
/// --runtime：使用远程 Runtime 源（含 Category 与 Swizzle 后真实 IMP）
@property (nonatomic) BOOL useRuntime;
+ (instancetype)defaultRequestWithTarget:(NSString *)target;
@end

@interface IRDObjMethodsResult : NSObject
@property (nonatomic, readonly, copy) NSString *className;
@property (nonatomic, readonly) uint64_t targetAddress;
@property (nonatomic, readonly) BOOL includeSuperclasses;
@property (nonatomic, readonly) BOOL useRuntime;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *methods;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDObjPropsRequest : NSObject
/// 类名或对象/类地址
@property (nonatomic, copy) NSString *target;
/// -f / --filter：按属性名或声明模糊过滤（忽略大小写）
@property (nonatomic, copy, nullable) NSString *filter;
/// --super：沿继承链展开父类属性（默认仅本类）
@property (nonatomic) BOOL includeSuperclasses;
/// --runtime：使用远程 Runtime 源
@property (nonatomic) BOOL useRuntime;
+ (instancetype)defaultRequestWithTarget:(NSString *)target;
@end

@interface IRDObjPropsResult : NSObject
@property (nonatomic, readonly, copy) NSString *className;
@property (nonatomic, readonly) uint64_t targetAddress;
@property (nonatomic, readonly) BOOL includeSuperclasses;
@property (nonatomic, readonly) BOOL useRuntime;
@property (nonatomic, readonly, copy) NSArray<NSString *> *properties;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDDebugSession (Object)

- (nullable IRDClassChainResult *)classChainAtAddress:(uint64_t)address
                                           useRuntime:(BOOL)useRuntime
                                                error:(NSError **)error;

- (nullable IRDIvarListResult *)ivarsAtAddress:(uint64_t)address
                                    useRuntime:(BOOL)useRuntime
                                 resolveValues:(BOOL)resolveValues
                                         error:(NSError **)error;

- (nullable IRDIvarPathResult *)ivarAtAddress:(uint64_t)address
                                      keyPath:(NSString *)keyPath
                                resolveValues:(BOOL)resolveValues
                                        error:(NSError **)error;

- (nullable IRDClassDumpResult *)classDumpWithRequest:(IRDClassDumpRequest *)request
                                                error:(NSError **)error;

- (nullable IRDObjChooseResult *)chooseInstancesWithRequest:(IRDObjChooseRequest *)request
                                                      error:(NSError **)error;

- (nullable IRDObjMethodsResult *)methodsWithRequest:(IRDObjMethodsRequest *)request
                                               error:(NSError **)error;

- (nullable IRDObjPropsResult *)propsWithRequest:(IRDObjPropsRequest *)request
                                           error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
