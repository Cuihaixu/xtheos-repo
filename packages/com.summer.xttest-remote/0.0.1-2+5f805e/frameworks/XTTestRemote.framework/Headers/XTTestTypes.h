//
//  XTTestTypes.h
//  XTTestRemote
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// 远程服务名统一短前缀（拼接后总长必须 < CONDUIT_SERVICE_NAME_MAX 即 128 字节）。
FOUNDATION_EXPORT NSString * const XTRemoteServicePrefix;

/// 单次远程结果中问题消息的最大字节预算（64KB，防 IPC 载荷膨胀）。
FOUNDATION_EXPORT const NSUInteger XTTestRemoteIssuePayloadLimit;

/// 测试用例问题类型。
typedef NS_ENUM(NSInteger, XTTestIssueKind) {
    XTTestIssueKindAssertionFailure = 0, // 断言失败
    XTTestIssueKindUncaughtException,    // 未捕获 Objective-C 异常
    XTTestIssueKindTimeout,              // 超时（Expectation / executionTimeAllowance）
    XTTestIssueKindSetUpFailure,         // setUpWithError 失败
    XTTestIssueKindWarning,              // XTWarn（只记录，不导致用例失败）
    XTTestIssueKindRemoteUnreachable,    // 远程服务探测超时 / 未注册
    XTTestIssueKindRemoteCrashed,        // 远端宿主崩溃（附 .ips）
    XTTestIssueKindRemoteTimeout,        // 远端阶段执行超时
};

/// 单条失败或告警记录。
@interface XTTestIssue : NSObject <NSSecureCoding>

@property (nonatomic, readonly) XTTestIssueKind kind;
@property (nonatomic, copy, readonly) NSString *message;
@property (nonatomic, copy, readonly, nullable) NSString *filePath;
@property (nonatomic, readonly) NSUInteger lineNumber;
@property (nonatomic, copy, readonly, nullable) NSString *stage;

- (instancetype)initWithKind:(XTTestIssueKind)kind
                     message:(NSString *)message
                    filePath:(nullable NSString *)filePath
                  lineNumber:(NSUInteger)lineNumber
                       stage:(nullable NSString *)stage NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

+ (instancetype)issueWithKind:(XTTestIssueKind)kind
                      message:(NSString *)message
                     filePath:(nullable NSString *)filePath
                   lineNumber:(NSUInteger)lineNumber
                        stage:(nullable NSString *)stage;

/// 序列化为 plist / JSON 安全字典。
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
/// 从字典反序列化；格式无效时返回 nil。
+ (nullable instancetype)issueWithDictionary:(NSDictionary<NSString *, id> *)dict;

/// 类型可读字符串（用于 JSON / 错误码）。
+ (NSString *)stringForKind:(XTTestIssueKind)kind;

@end

/// 测试失败或调试附件（文本 / JSON / 文件路径）。
/// 远程回传及 --ai 模式下文件类附件只传路径，不传文件内容。
@interface XTAttachment : NSObject <NSSecureCoding>

@property (nonatomic, copy, nullable) NSString *name;
@property (nonatomic, copy, readonly) NSString *mimeType;
@property (nonatomic, copy, readonly, nullable) NSString *textValue;
@property (nonatomic, copy, readonly, nullable) NSString *filePath;

+ (instancetype)attachmentWithString:(NSString *)string name:(nullable NSString *)name;
+ (instancetype)attachmentWithFileAtPath:(NSString *)path name:(nullable NSString *)name;
+ (instancetype)attachmentWithJSONObject:(id)object name:(nullable NSString *)name;

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
+ (nullable instancetype)attachmentWithDictionary:(NSDictionary<NSString *, id> *)dict;

@end

/// 单条用例执行状态。
typedef NS_ENUM(NSInteger, XTTestCaseStatus) {
    XTTestCaseStatusPassed = 0,
    XTTestCaseStatusFailed,
    XTTestCaseStatusSkipped,
};

NS_ASSUME_NONNULL_END
