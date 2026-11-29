//
//  IRDScriptEngine.h
//  IRDebugKit
//

#import <Foundation/Foundation.h>
#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

typedef void (^IRDScriptLogHandler)(NSString *level, NSString *message);

@interface IRDScriptRunResult : NSObject
@property (nonatomic, readonly) int exitCode;
@property (nonatomic, readonly, copy) NSString *reason;
@property (nonatomic, readonly, copy, nullable) NSString *errorMessage;
@property (nonatomic, readonly) NSTimeInterval elapsedSeconds;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDScriptEngine : NSObject

@property (nonatomic, readonly) IRDDebugSession *session;
@property (nonatomic, copy, nullable) IRDScriptLogHandler logHandler;

- (instancetype)initWithSession:(IRDDebugSession *)session;

/// 运行一段 JS 脚本源码。顶层同步执行；若注册了活跃观察点，则阻塞等待直到排空、脚本调用 session.exit()、超时或外部调用 -requestStop。
- (IRDScriptRunResult *)runScript:(NSString *)source
                         filename:(nullable NSString *)filename
                      durationSec:(double)durationSec;

/// 线程安全、信号安全：请求中断正在等待事件循环的脚本（如 Ctrl+C）。
- (void)requestStopWithReason:(NSString *)reason exitCode:(int)exitCode;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
