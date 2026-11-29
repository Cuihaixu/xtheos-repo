//
//  IRDDebugSession+Agent.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>
#import <IRDebugKit/IRDDebugSession+Image.h>

NS_ASSUME_NONNULL_BEGIN

/// 目标进程内 IRDebugAgent 握手信息。
@interface IRDAgentInfo : NSObject

@property (nonatomic, copy, readonly) NSString *serviceName;
@property (nonatomic, readonly) pid_t pid;
@property (nonatomic, copy, readonly) NSString *processName;
@property (nonatomic, copy, readonly) NSString *bundleID;
@property (nonatomic, copy, readonly) NSString *agentVersion;
@property (nonatomic, copy, readonly) NSString *irexVersion;
@property (nonatomic, copy, readonly) NSString *dobbyVersion;
@property (nonatomic, copy, readonly) NSArray<NSString *> *capabilities;
@property (nonatomic, readonly, getter=isAlreadyLoaded) BOOL alreadyLoaded;

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;

@end

@interface IRDDebugSession (Agent)

/// 仅尝试连接目标进程内**已经加载**的 IRDebugAgent（绝不触发 dlopen 注入）；若未加载返回 NO。
- (BOOL)connectExistingAgentIfLoaded;

/// 按需加载并连接目标进程内的 IRDebugAgent.dylib（已加载时直接复用现有 Conduit 服务）。
/// 在 RootHide 环境下若目标 App 处于黑名单隔离态，会直接返回明确诊断错误而不隐式修改配置。
- (nullable IRDAgentInfo *)ensureAgentLoadedWithMode:(IRDImageLoadMode)mode
                                               error:(NSError * _Nullable * _Nullable)error;

/// 向已连接的 IRDebugAgent 发送单次 RPC 指令并同步等待回复字典。
- (nullable NSDictionary<NSString *, id> *)sendAgentCommand:(NSDictionary<NSString *, id> *)payload
                                                      error:(NSError * _Nullable * _Nullable)error;

/// 注册接收 IRDebugAgent 主动推送事件（如 hook_hit）的回调处理器，返回取消令牌字符串。
- (NSString *)addAgentPushEventHandler:(void (^)(NSDictionary<NSString *, id> *event))handler;

/// 移除已注册的 Agent 推送事件处理器。
- (void)removeAgentPushEventHandler:(NSString *)token;

/// 断开与 IRDebugAgent 的 Conduit 长连接（自动触发目标进程内对应会话资源的清理）。
- (void)disconnectAgent;

@end

NS_ASSUME_NONNULL_END
