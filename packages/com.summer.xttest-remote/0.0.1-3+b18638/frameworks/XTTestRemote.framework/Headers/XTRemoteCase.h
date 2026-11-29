//
//  XTRemoteCase.h
//  XTTestRemote
//
//  Tweak 侧远程测试用例基类：子类实现 +remoteIdentifier 与 -test 即可通过反射自动注册
//  到全局 Conduit 服务（xttest.<remoteIdentifier>），由 CLI 侧用例跨进程驱动执行。
//

#import <Foundation/Foundation.h>
#import <XTTestRemote/XTTestTypes.h>
#import <XTTestRemote/XTTestExpectation.h>

NS_ASSUME_NONNULL_BEGIN

@interface XTRemoteCase : NSObject

/// 远端全局唯一标识（建议反向域名前缀防撞，如 @"com.summer.wx.hook-verify"）。
/// 拼接 "xttest." 后总长必须 < 128 字节。
+ (NSString *)remoteIdentifier;

/// 断言失败后是否继续执行后续代码，默认 YES（同 Apple XCTest）。
@property (nonatomic) BOOL continueAfterFailure;

/// 单次 -test 允许的最长执行时间（秒），默认 60s。
@property (nonatomic) NSTimeInterval executionTimeAllowance;

- (BOOL)setUpWithError:(NSError * _Nullable * _Nullable)error;
- (void)setUp;
- (void)test;
- (void)tearDown;
- (BOOL)tearDownWithError:(NSError * _Nullable * _Nullable)error;

- (XTTestExpectation *)expectationWithDescription:(NSString *)description;
- (XTPredicateExpectation *)expectationWithDescription:(NSString *)description
                                             condition:(BOOL (^)(void))block;
- (void)waitForExpectations:(NSArray<XTTestExpectation *> *)expectations
                    timeout:(NSTimeInterval)seconds;
- (void)addAttachment:(XTAttachment *)attachment;

/// 主动启动或刷新当前进程中所有 XTRemoteCase 子类的 Conduit 服务注册（默认在加载完成后自动触发）。
+ (void)registerAllRemoteCases;

@end

NS_ASSUME_NONNULL_END
