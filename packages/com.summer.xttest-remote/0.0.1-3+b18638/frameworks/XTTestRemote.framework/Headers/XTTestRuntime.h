//
//  XTTestRuntime.h
//  XTTestRemote
//
//  XTTest 与 XTTestRemote 共享的执行上下文与 Conduit 远程协议约定。
//

#import <Foundation/Foundation.h>
#import <XTTestRemote/XTTestTypes.h>
#import <XTTestRemote/XTTestExpectation.h>

NS_ASSUME_NONNULL_BEGIN

// ==================== 执行上下文 ====================

/// 单条用例运行时的线程安全上下文（支持跨线程记录异步断言与附件）。
@interface XTTestExecutionContext : NSObject

@property (nonatomic) BOOL continueAfterFailure;
@property (nonatomic, copy, nullable) NSString *currentStage;

@property (nonatomic, readonly) NSArray<XTTestIssue *> *issues;
@property (nonatomic, readonly) NSArray<XTTestIssue *> *warnings;
@property (nonatomic, readonly) NSArray<XTAttachment *> *attachments;
@property (nonatomic, readonly, getter=isSkipped) BOOL skipped;
@property (nonatomic, copy, readonly, nullable) NSString *skipReason;
@property (nonatomic, readonly) BOOL hasFailure;

/// 当前线程（或全局回退）激活的上下文。
+ (nullable XTTestExecutionContext *)currentContext;

/// 压入当前执行上下文并运行 block，自动拦截控制流异常与未捕获异常。
- (void)performWithBlock:(void (^)(void))block;

- (void)recordIssue:(XTTestIssue *)issue;
- (void)recordWarning:(XTTestIssue *)warning;
- (void)addAttachment:(XTAttachment *)attachment;
- (void)markSkippedWithReason:(NSString *)reason;

/// 对齐 XTTestCase / XTRemoteCase 的 waitForExpectations:timeout:，超时或违规自动记 issue。
- (void)waitForExpectations:(NSArray<XTTestExpectation *> *)expectations
                    timeout:(NSTimeInterval)seconds;

/// 导出为远程回传用的 plist 字典（issues 总字节截断在 64KB 以内）。
- (NSDictionary<NSString *, id> *)remotePayloadDictionary;

/// 将远程回传的字典合并进当前上下文。
- (void)mergeRemotePayloadDictionary:(NSDictionary<NSString *, id> *)payload;

@end

// ==================== 远程协议常量与校验 ====================

FOUNDATION_EXPORT NSString * const XTRemoteProtocolActionKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolTokenKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolTimeoutKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolActionProbe;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolActionSetUp;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolActionTest;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolActionTearDown;

FOUNDATION_EXPORT NSString * const XTRemoteProtocolOKKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolErrorKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolHostPIDKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolHostProcessKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolHostBundleIDKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolIssuesKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolWarningsKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolAttachmentsKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolSkippedKey;
FOUNDATION_EXPORT NSString * const XTRemoteProtocolSkipReasonKey;

/// 校验 remoteIdentifier 合法性（非空、合法字符、加 "xttest." 前缀后 UTF-8 长度 < 128）。
FOUNDATION_EXPORT BOOL XTRemoteValidateIdentifier(NSString * _Nullable identifier,
                                                  NSString * _Nullable * _Nullable errorMessage);

/// 将 remoteIdentifier 转为全局 Conduit 服务名（"xttest.<identifier>"）；非法时返回 nil。
FOUNDATION_EXPORT NSString * _Nullable XTRemoteServiceNameForIdentifier(NSString *identifier);

NS_ASSUME_NONNULL_END
