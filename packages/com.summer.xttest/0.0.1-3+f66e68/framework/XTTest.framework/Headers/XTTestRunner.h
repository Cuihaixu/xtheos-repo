//
//  XTTestRunner.h
//  XTTest
//

#import <Foundation/Foundation.h>
#import <XTTest/XTTestCase.h>
#import <XTTest/XTTestSpec.h>
#import <XTTest/XTTestObservation.h>

NS_ASSUME_NONNULL_BEGIN

/// 静态体检问题项（供 test check 与 --xt-describe errors[] 共用）。
@interface XTTestValidationIssue : NSObject

@property (nonatomic, copy, readonly) NSString *code;        // 如 @"test/missing-field" / @"test/duplicate-id"
@property (nonatomic, copy, readonly) NSString *className;
@property (nonatomic, copy, readonly) NSString *message;
@property (nonatomic, readonly, getter=isWarning) BOOL warning;

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;

@end

/// 已发现并解析的模块元数据记录。
@interface XTTestModuleRecord : NSObject
@property (nonatomic, readonly, nullable) Class moduleClass; // 默认模块为 nil
@property (nonatomic, copy, readonly) NSString *modulePath;  // 如 @"aweme" / @"aweme/feed"
@property (nonatomic, readonly) XTModuleSpec *spec;
@property (nonatomic, copy, readonly) NSArray<Class> *ancestorModuleClasses; // 含自身的父→子链
@end

/// 已发现并解析的用例元数据记录。
@interface XTTestCaseRecord : NSObject
@property (nonatomic, readonly) Class caseClass;
@property (nonatomic, copy, readonly) NSString *modulePath;
@property (nonatomic, copy, readonly) NSString *caseId;
@property (nonatomic, readonly) XTTestSpec *spec;
@property (nonatomic, readonly) XTTestScope effectiveScope;
@property (nonatomic, readonly) BOOL overridesTestMethod;
@property (nonatomic, copy, readonly) NSArray<Class> *ancestorModuleClasses; // 父→子模块类链
- (NSDictionary<NSString *, id> *)describeDictionary;
@end

/// 反射发现、模块树构建、必填校验与导出缓存的核心目录对象。
@interface XTTestCatalog : NSObject

@property (nonatomic, copy, readonly) NSString *defaultModuleName;
@property (nonatomic, copy, readonly) NSArray<XTTestModuleRecord *> *modules;
@property (nonatomic, copy, readonly) NSArray<XTTestCaseRecord *> *cases;
@property (nonatomic, copy, readonly) NSArray<XTTestValidationIssue *> *errors;
@property (nonatomic, copy, readonly) NSArray<XTTestValidationIssue *> *warnings;

/// 扫描当前进程中全部 XTTestCase 子类，构建模块树并执行完整静态体检。
+ (instancetype)discoverWithDefaultModuleName:(nullable NSString *)defaultModuleName;

/// 针对指定子类列表构建目录（便于单元测试隔离验证）。
+ (instancetype)catalogWithClasses:(NSArray<Class> *)classes
                 defaultModuleName:(nullable NSString *)defaultModuleName;

/// 查询某条用例记录。
- (nullable XTTestCaseRecord *)caseRecordForModule:(NSString *)modulePath caseId:(NSString *)caseId;

/// 导出给 --xt-describe 与 test exportcache 使用的结构化载荷（含 testEntry / tests / modules / errors）。
- (NSDictionary<NSString *, id> *)describePayloadWithEntry:(NSArray<NSString *> *)testEntry;

/// 格式化 `test list` 文本输出。
- (NSString *)formattedListOutputForIagent:(BOOL)fromIagent;

/// 格式化 `test info <module> <case>` 完整用例文档输出。
- (nullable NSString *)formattedInfoOutputForModule:(NSString *)modulePath caseId:(NSString *)caseId;

/// 格式化 `test check` 静态体检报告。
- (NSString *)formattedCheckReport;

/// 工具方法：将类名按模块路径前缀推导为 kebab-case caseId。
+ (NSString *)derivedCaseIdFromClassName:(NSString *)className modulePath:(NSString *)modulePath;

/// 工具方法：先剥离可选 ObjC 工程类前缀（如 @"Rex"），再按模块路径前缀推导为 kebab-case caseId。
+ (NSString *)derivedCaseIdFromClassName:(NSString *)className
                              modulePath:(NSString *)modulePath
                             classPrefix:(nullable NSString *)classPrefix;

@end

/// 测试执行核心（与展示解耦，支持本地执行 + 远程 Conduit 四阶段驱动）。
@interface XTTestRunner : NSObject

+ (instancetype)defaultRunner;

- (void)addObserver:(id<XTTestObservation>)observer;
- (void)removeObserver:(id<XTTestObservation>)observer;

/// 按当前进程反射发现结果执行指定范围的用例。
- (NSArray<XTTestCaseResult *> *)runWithModule:(nullable NSString *)modulePath
                                         cases:(nullable NSArray<NSString *> *)caseIds
                                         skips:(nullable NSArray<NSString *> *)skipIds
                                    fromIagent:(BOOL)fromIagent;

/// 使用指定目录对象执行（便于单元测试与自定义筛选）。
- (NSArray<XTTestCaseResult *> *)runCatalog:(XTTestCatalog *)catalog
                                     module:(nullable NSString *)modulePath
                                      cases:(nullable NSArray<NSString *> *)caseIds
                                      skips:(nullable NSArray<NSString *> *)skipIds
                                 fromIagent:(BOOL)fromIagent;

/// 完整执行入口：支持跨模块筛选（-k/--filter）、重复执行（--repeat）与首错即停（-x/--fail-fast）。
- (NSArray<XTTestCaseResult *> *)runCatalog:(XTTestCatalog *)catalog
                                     module:(nullable NSString *)modulePath
                                      cases:(nullable NSArray<NSString *> *)caseIds
                                      skips:(nullable NSArray<NSString *> *)skipIds
                                     filter:(nullable NSString *)filterPattern
                                     repeat:(NSUInteger)repeatCount
                                   failFast:(BOOL)failFast
                                 fromIagent:(BOOL)fromIagent;

@end

NS_ASSUME_NONNULL_END
