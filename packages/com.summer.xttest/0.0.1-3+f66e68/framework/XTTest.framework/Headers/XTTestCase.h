//
//  XTTestCase.h
//  XTTest
//

#import <Foundation/Foundation.h>
#import <XTTestRemote/XTTestTypes.h>
#import <XTTestRemote/XTTestExpectation.h>
#import <XTTest/XTTestSpec.h>

NS_ASSUME_NONNULL_BEGIN

/// XTTest 模块基类与用例基类（一类一用例；模块与用例互斥）。
@interface XTTestCase : NSObject

// ==================== 模块类声明 ====================

/// 重写此方法即声明本类为模块基类；子类再重写即形成子模块嵌套。
/// 注意：模块类不可同时实现 -test 或配置 spec.remoteIdentifier。
+ (void)configureModule:(XTModuleSpec *)module;

/// 模块级准备（仅模块类生效，每模块执行一次，父模块 → 子模块顺序）。
+ (void)setUp;

/// 模块级清理（仅模块类生效，每模块执行一次，子模块 → 父模块顺序）。
+ (void)tearDown;

// ==================== 用例类声明 ====================

/// 可选覆盖用例标识；默认由类名自动推导（去 Test 后缀 → 去完整模块路径前缀 → 驼峰转 kebab）。
+ (nullable NSString *)caseName;

/// 实例化后由框架调用一次，填写元数据与依赖（不执行副作用）。
- (void)configure:(XTTestSpec *)spec;

// ==================== 实例生命周期 ====================

/// 断言失败后是否继续执行后续语句，默认 YES（操作类模块推荐在模块 -setUp 中设为 NO）。
@property (nonatomic) BOOL continueAfterFailure;

/// 实例级准备（返回 NO 记为 fail）。
- (BOOL)setUpWithError:(NSError * _Nullable * _Nullable)error;
- (void)setUp;

/// 用例主体；若配置了 spec.remoteIdentifier 且未重写 -test，默认自动执行远程 4 阶段 IPC。
- (void)test;

/// 实例级清理。
- (void)tearDown;
- (BOOL)tearDownWithError:(NSError * _Nullable * _Nullable)error;

// ==================== 异步等待 / 附件 / 远程执行 ====================

- (XTTestExpectation *)expectationWithDescription:(NSString *)description;
- (XTPredicateExpectation *)expectationWithDescription:(NSString *)description
                                             condition:(BOOL (^)(void))block;
- (void)waitForExpectations:(NSArray<XTTestExpectation *> *)expectations
                    timeout:(NSTimeInterval)seconds;
- (void)addAttachment:(XTAttachment *)attachment;

/// 在重写的 -test 中显式触发当前 spec.remoteIdentifier 绑定的远程 4 阶段执行。
- (void)runRemoteCase;

@end

NS_ASSUME_NONNULL_END

/// 轻量用例定义宏：保持“一类一用例”隔离与 4 个必填元数据规范，显著减少纯 C 单测样板代码。
/// 用法：
///   XT_DEFINE_TEST_CASE(RexTraceLimitsTest, RexTraceModule,
///                       @"验证缓冲区上限", @"防越界", @"写入超限记录", @"自动截断") {
///       XTAssertEqual(rex_trace_write(), 0);
///   }
///   @end
#define XT_DEFINE_TEST_CASE(ClassName, SuperClass, Summary, Purpose, Approach, Expect) \
    @interface ClassName : SuperClass @end \
    @implementation ClassName \
    - (void)configure:(XTTestSpec *)spec { \
        spec.summary  = (Summary); \
        spec.purpose  = (Purpose); \
        spec.approach = (Approach); \
        spec.expect   = (Expect); \
    } \
    - (void)test
