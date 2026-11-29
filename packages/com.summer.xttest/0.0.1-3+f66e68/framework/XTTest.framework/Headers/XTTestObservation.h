//
//  XTTestObservation.h
//  XTTest
//

#import <Foundation/Foundation.h>
#import <XTTestRemote/XTTestTypes.h>
#import <XTTest/XTTestSpec.h>

NS_ASSUME_NONNULL_BEGIN

/// 单条用例的执行结果快照。
@interface XTTestCaseResult : NSObject

@property (nonatomic, copy, readonly) NSString *modulePath;
@property (nonatomic, copy, readonly) NSString *caseId;
@property (nonatomic, copy, readonly) NSString *summary;
@property (nonatomic, readonly) XTTestCaseStatus status;
@property (nonatomic, readonly) NSTimeInterval duration;
@property (nonatomic, copy, readonly, nullable) NSString *skipReason;
@property (nonatomic, copy, readonly) NSArray<XTTestIssue *> *issues;
@property (nonatomic, copy, readonly) NSArray<XTTestIssue *> *warnings;
@property (nonatomic, copy, readonly) NSArray<XTAttachment *> *attachments;

- (instancetype)initWithModulePath:(NSString *)modulePath
                            caseId:(NSString *)caseId
                           summary:(NSString *)summary
                            status:(XTTestCaseStatus)status
                          duration:(NSTimeInterval)duration
                        skipReason:(nullable NSString *)skipReason
                            issues:(NSArray<XTTestIssue *> *)issues
                          warnings:(NSArray<XTTestIssue *> *)warnings
                       attachments:(NSArray<XTAttachment *> *)attachments NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

- (NSDictionary<NSString *, id> *)dictionaryRepresentation;

@end

/// 执行与展示解耦的观察者协议（对齐 XCTestObservation）。
@protocol XTTestObservation <NSObject>
@optional
- (void)testSuiteWillStart:(NSUInteger)totalCases;
- (void)testModuleWillStart:(NSString *)modulePath;
- (void)testCaseWillStart:(NSString *)modulePath caseId:(NSString *)caseId spec:(XTTestSpec *)spec;
- (void)testCaseDidFinish:(XTTestCaseResult *)result;
- (void)testModuleDidFinish:(NSString *)modulePath;
- (void)testSuiteDidFinish:(NSArray<XTTestCaseResult *> *)results duration:(NSTimeInterval)duration;
@end

/// 终端观察者：默认 pytest 风格带色进度点（`.` / `F` / `s`），verbose=YES 时逐条显示状态与耗时；
/// 末尾汇总失败详情、告警列表与跳过列表。非终端 / NO_COLOR / colorEnabled=NO 自动无色。
@interface XTConsoleTestObserver : NSObject <XTTestObservation>
@property (nonatomic) BOOL colorEnabled;
@property (nonatomic) BOOL verbose;
- (instancetype)initWithColorEnabled:(BOOL)colorEnabled;
- (instancetype)initWithColorEnabled:(BOOL)colorEnabled verbose:(BOOL)verbose;
@end

/// JSON 流观察者（--ai / --json 模式）：每行输出一条 NDJSON 事件。
@interface XTJSONTestObserver : NSObject <XTTestObservation>
@end

NS_ASSUME_NONNULL_END
