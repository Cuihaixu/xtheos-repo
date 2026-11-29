//
//  IRDRootHideManager.h
//  IRDebugKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// 单条 RootHide 应用黑名单/注入权限配置。
@interface IRDRootHideAppEntry : NSObject

@property (nonatomic, copy, readonly) NSString *bundleID;
/// 是否处于 RootHide 黑名单隔离态（appconfig[bundleID] == YES，禁止注入）。
@property (nonatomic, readonly, getter=isBlacklisted) BOOL blacklisted;
/// 是否允许动态注入（!blacklisted）。
@property (nonatomic, readonly, getter=isInjectionAllowed) BOOL injectionAllowed;
/// 是否在 RootHideConfig.plist 的 appconfig 中显式存在。
@property (nonatomic, readonly, getter=isConfigured) BOOL configured;

- (instancetype)initWithBundleID:(NSString *)bundleID
                     blacklisted:(BOOL)blacklisted
                      configured:(BOOL)configured;

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;

@end

/// RootHide 黑名单与动态注入权限管理器（读写 RootHideConfig.plist，不隐式修改）。
@interface IRDRootHideManager : NSObject

/// 当前设备是否为 RootHide 越狱环境。
+ (BOOL)isRootHideEnvironment;

/// RootHideConfig.plist 的实际路径（自动经 jbroot 换算）。
+ (NSString *)configPath;

/// 列出 RootHideConfig.plist 中已配置的全部应用条目（按 bundleID 升序）。
+ (nullable NSArray<IRDRootHideAppEntry *> *)listEntriesWithError:(NSError * _Nullable * _Nullable)error;

/// 查询指定 bundleID 的黑名单与注入权限状态（未显式配置时默认允许注入，configured=NO）。
+ (nullable IRDRootHideAppEntry *)entryForBundleID:(NSString *)bundleID
                                             error:(NSError * _Nullable * _Nullable)error;

/// 快捷查询指定 bundleID 是否在 RootHide 黑名单中（禁止注入）。
+ (BOOL)isBundleIDBlacklisted:(NSString *)bundleID
                        error:(NSError * _Nullable * _Nullable)error;

/// 显式开启或关闭指定应用的动态注入权限。
/// @param allowed YES = 允许注入（关闭黑名单，appconfig[bundleID]=NO）；NO = 禁止注入（开启黑名单隔离，appconfig[bundleID]=YES）。
+ (BOOL)setInjectionAllowed:(BOOL)allowed
                forBundleID:(NSString *)bundleID
                      error:(NSError * _Nullable * _Nullable)error;

/// 从 appconfig 中移除指定 bundleID 的显式配置（恢复默认允许态）。
+ (BOOL)removeConfigForBundleID:(NSString *)bundleID
                          error:(NSError * _Nullable * _Nullable)error;

@end

NS_ASSUME_NONNULL_END
