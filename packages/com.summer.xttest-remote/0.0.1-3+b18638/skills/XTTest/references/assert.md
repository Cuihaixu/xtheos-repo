# XTAssert 断言与异步等待速查表

所有断言宏、流程控制宏、异步期望与附件均位于 `XTTestRemote.framework`（CLI 侧通过 `<XTTest/XTTest.h>` 自动引入，Tweak/RootApp 侧通过 `<XTTestRemote/XTTestRemote.h>` 引入）。

## 1. 布尔与空值断言

| 宏 | 说明 |
| --- | --- |
| `XTAssert(expr, ...)` | 断言 `expr` 为真 |
| `XTAssertTrue(expr, ...)` | 同 `XTAssert` |
| `XTAssertFalse(expr, ...)` | 断言 `expr` 为假 |
| `XTAssertNil(obj, ...)` | 断言 ObjC 对象为 `nil`（失败时打印对象描述） |
| `XTAssertNotNil(obj, ...)` | 断言 ObjC 对象非 `nil` |

## 2. 标量、浮点精度与对象比较

标量比较断言失败时会自动通过 `@encode` 格式化打印左右两侧的实际值（同时兼容 ObjC 与 ObjC++），如：`XTAssertEqual(a, b) failed: (3) is not equal to (5)`。

| 宏 | 说明 |
| --- | --- |
| `XTAssertEqual(a, b, ...)` | 标量/指针/枚举相等 |
| `XTAssertNotEqual(a, b, ...)` | 标量/指针/枚举不等 |
| `XTAssertEqualWithAccuracy(a, b, acc, ...)` | 浮点近似相等（`fabs(a - b) <= fabs(acc)`，NaN 必败） |
| `XTAssertNotEqualWithAccuracy(a, b, acc, ...)` | 浮点近似不等 |
| `XTAssertEqualObjects(o1, o2, ...)` | ObjC 对象相等（`o1 == o2 \|\| [o1 isEqual:o2]`） |
| `XTAssertNotEqualObjects(o1, o2, ...)` | ObjC 对象不等 |
| `XTAssertGreaterThan(a, b, ...)` | `a > b` |
| `XTAssertGreaterThanOrEqual(a, b, ...)` | `a >= b` |
| `XTAssertLessThan(a, b, ...)` | `a < b` |
| `XTAssertLessThanOrEqual(a, b, ...)` | `a <= b` |

## 3. 异常断言（6 种）

内部控制流异常（`XTSkip*` / `continueAfterFailure = NO` 中止）会自动透传，不会被异常断言误吞。

| 宏 | 说明 |
| --- | --- |
| `XTAssertThrows(expr, ...)` | 断言抛出任意异常 |
| `XTAssertThrowsSpecific(expr, Class, ...)` | 断言抛出指定类或其子类异常 |
| `XTAssertThrowsSpecificNamed(expr, Class, name, ...)` | 断言抛出指定类且 `name` 匹配的 `NSException` |
| `XTAssertNoThrow(expr, ...)` | 断言不抛出异常 |
| `XTAssertNoThrowSpecific(expr, Class, ...)` | 断言不抛出指定类异常 |
| `XTAssertNoThrowSpecificNamed(expr, Class, name, ...)` | 断言不抛出指定类且指定名异常 |

## 4. 流程控制、告警与预期失败

| 宏 | 行为 |
| --- | --- |
| `XTFail(...)` | 无条件记录失败（受 `continueAfterFailure` 控制） |
| `XTSkip(reason)` | 立即中止当前用例并记为 `SKIP`（不计失败，仍执行 `tearDown`） |
| `XTSkipIf(expr, reason)` | `expr` 为真时跳过 |
| `XTSkipUnless(expr, reason)` | `expr` 为假时跳过 |
| `XTWarn(fmt, ...)` | 记录非致命告警（不导致用例失败，汇总显示在 `=== 告警列表 ===`） |
| `XTExpectFailure(reason, ^{ ... })` | 严格预期失败：块内断言失败被吞掉；若**没失败**反而报错 |
| `XTExpectFailureNonStrict(reason, ^{ ... })` | 宽松预期失败：块内失败或通过都不报错 |

## 5. 异步期望与等待（`XTTestExpectation` / `XTWaiter`）

```objc
XTTestExpectation *exp = [self expectationWithDescription:@"回调触发"];
exp.expectedFulfillmentCount = 2;    // 默认 1
exp.assertForOverFulfill = YES;      // 默认 YES（超额 fulfill 记录失败）
// exp.inverted = YES;               // 倒置：超时未触发才算通过

dispatch_async(dispatch_get_global_queue(0, 0), ^{
    [exp fulfill];
    [exp fulfill];
});
[self waitForExpectations:@[exp] timeout:3.0];

// 条件轮询期望
XTPredicateExpectation *pred = [self expectationWithDescription:@"就绪" condition:^BOOL{
    return isReady();
}];
[self waitForExpectations:@[pred] timeout:2.0];
```
