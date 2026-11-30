//
//  XTTestExpectation.h
//  XTTestRemote
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// 对齐 XCTestExpectation 的异步等待原语。
@interface XTTestExpectation : NSObject

@property (nonatomic, copy, readonly) NSString *expectationDescription;

/// 需要 fulfill 的次数，默认 1。
@property (nonatomic) NSUInteger expectedFulfillmentCount;

/// 超过 expectedFulfillmentCount 时是否触发断言失败，默认 YES。
@property (nonatomic) BOOL assertForOverFulfill;

/// 倒置期望：在超时内如果被 fulfill 则视为失败，默认 NO。
@property (nonatomic, getter=isInverted) BOOL inverted;

- (instancetype)initWithDescription:(NSString *)description NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/// 标记期望达成一次（线程安全）。
- (void)fulfill;

@end

/// 基于条件 block 或 NSPredicate 的轮询期望。
@interface XTPredicateExpectation : XTTestExpectation

/// 轮询间隔（秒），默认 0.05s。
@property (nonatomic) NSTimeInterval pollInterval;

- (instancetype)initWithPredicate:(NSPredicate *)predicate
                           object:(nullable id)object;

- (instancetype)initWithDescription:(NSString *)description
                          condition:(BOOL (^)(void))block;

@end

/// 等待结果，对齐 XCTWaiterResult。
typedef NS_ENUM(NSInteger, XTWaiterResult) {
    XTWaiterResultCompleted = 1,
    XTWaiterResultTimedOut,
    XTWaiterResultIncorrectOrder,
    XTWaiterResultInvertedFulfillment,
    XTWaiterResultInterrupted,
};

/// 异步期望等待器，对齐 XCTWaiter。
@interface XTWaiter : NSObject

+ (XTWaiterResult)waitForExpectations:(NSArray<XTTestExpectation *> *)expectations
                              timeout:(NSTimeInterval)seconds;

+ (XTWaiterResult)waitForExpectations:(NSArray<XTTestExpectation *> *)expectations
                              timeout:(NSTimeInterval)seconds
                         enforceOrder:(BOOL)enforceOrder;

- (XTWaiterResult)waitForExpectations:(NSArray<XTTestExpectation *> *)expectations
                              timeout:(NSTimeInterval)seconds
                         enforceOrder:(BOOL)enforceOrder;

/// 中断正在等待的 waiter。
- (void)interrupt;

@end

NS_ASSUME_NONNULL_END
