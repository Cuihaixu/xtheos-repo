//
//  XTTestSpec.h
//  XTTest
//

#import <Foundation/Foundation.h>
#import <XTTestRemote/XTTestTypes.h>

NS_ASSUME_NONNULL_BEGIN

/// 用例 / 模块作用域（互斥枚举；模块与用例取更严，iagent 与 local 冲突按 archived + 警告）。
typedef NS_ENUM(NSInteger, XTTestScope) {
    XTTestScopePublic = 0, // 本地终端与 iagent / MCP 均可见可跑（默认）
    XTTestScopeIagent,     // 仅 iagent / MCP 可见可跑
    XTTestScopeLocal,      // 仅本地终端可见可跑
    XTTestScopeArchived,   // 归档（不导出、不执行）
};

FOUNDATION_EXPORT NSString *XTTestScopeToString(XTTestScope scope);

/// 环境依赖抽象（运行前独立阶段检查，不满足 → skip，非 fail）。
@interface XTRequirement : NSObject

@property (nonatomic, copy, readonly) NSString *kind;            // @"app" / @"deb" / @"file" / @"custom"
@property (nonatomic, copy, readonly) NSString *descriptionText;
@property (nonatomic, copy, readonly, nullable) NSString *target;
@property (nonatomic, copy, readonly, nullable) NSString *versionConstraint;

/// 静态校验依赖声明是否合法（不访问设备状态）。
- (BOOL)validate:(NSString * _Nullable * _Nullable)errorMessage;

/// 运行前实际检查环境是否满足（必要时向 iagentd 特权查询）。
- (BOOL)evaluateWithFailureReason:(NSString * _Nullable * _Nullable)reason;

/// 序列化为导出缓存字典。
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;

@end

/// 依赖指定 App 已安装（按 bundleID，必要时经 iagentd 特权查询）。
FOUNDATION_EXPORT XTRequirement *XTRequireApp(NSString *bundleID);

/// 依赖指定 deb 包已安装且满足可选版本约束（如 @">=1.0"、@"=1.2.3"）。
FOUNDATION_EXPORT XTRequirement *XTRequireDeb(NSString *packageID, NSString * _Nullable versionConstraint);

/// 依赖指定路径存在（支持越狱根换算）。
FOUNDATION_EXPORT XTRequirement *XTRequireFile(NSString *path);

/// 声明式自定义环境检查兜底。
FOUNDATION_EXPORT XTRequirement *XTRequireCustom(NSString *description,
                                                 BOOL (^check)(NSString * _Nullable * _Nullable reason));

/// 模块规格描述对象（在 +configureModule: 中填写）。
@interface XTModuleSpec : NSObject

@property (nonatomic, copy) NSString *name;                  // 必填（模块路径段）
@property (nonatomic, copy) NSString *summary;               // 必填（缺报 100）
@property (nonatomic, copy, nullable) NSString *detail;      // 选填
@property (nonatomic, copy, nullable) NSString *classPrefix; // 选填：ObjC 工程类前缀（如 @"Rex"），推导 caseId 前先剥离，子模块自动继承
@property (nonatomic, copy, nullable) NSArray<NSString *> *tags;
@property (nonatomic) XTTestScope scope;                     // 默认 XTTestScopePublic

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;

@end

/// 测试用例规格描述对象（在 -configure: 中填写）。
@interface XTTestSpec : NSObject

// 4 个必填字段（缺任一 → test check / --xt-describe 报 test/missing-field，退出码 100）
@property (nonatomic, copy) NSString *summary;               // 一句话简介
@property (nonatomic, copy) NSString *purpose;               // 测试功能
@property (nonatomic, copy) NSString *approach;              // 测试思路
@property (nonatomic, copy) NSString *expect;                // 预期结果

// 选填字段
@property (nonatomic, copy, nullable) NSString *detail;
@property (nonatomic, copy, nullable) NSArray<NSString *> *tags;
@property (nonatomic, copy, nullable) NSArray<XTRequirement *> *requirements;
@property (nonatomic) XTTestScope scope;                     // 默认 XTTestScopePublic
@property (nonatomic) NSTimeInterval executionTimeAllowance; // 默认 60s

// 远程进程内测试绑定（选填，只需与 Tweak 侧 XTRemoteCase 约定同一 remoteIdentifier）
@property (nonatomic, copy, nullable) NSString *remoteIdentifier;
@property (nonatomic) NSTimeInterval remoteConnectTimeout;   // 探测重试超时，默认 10s

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;

@end

NS_ASSUME_NONNULL_END
