//
//  XTAssert.h
//  XTTestRemote
//
//  对齐 XCTest 的全套断言宏族，并新增 XTWarn / XTExpectFailure / XTSkip*。
//

#import <Foundation/Foundation.h>
#import <math.h>
#import <XTTestRemote/XTTestTypes.h>

NS_ASSUME_NONNULL_BEGIN

/// 判断被捕获的异常是否为 XTTest 内部控制流异常（跳过/中止）。
FOUNDATION_EXPORT BOOL _XTIsControlException(id _Nullable exception);

/// 内部运行时记录入口（供断言宏调用）。
FOUNDATION_EXPORT void _XTRecordAssertionFailure(const char *file,
                                                 NSUInteger line,
                                                 NSString *conditionDescription,
                                                 NSString * _Nullable userMessage);

FOUNDATION_EXPORT void _XTRecordWarning(const char *file,
                                        NSUInteger line,
                                        NSString *message);

FOUNDATION_EXPORT void _XTRecordSkip(const char *file,
                                     NSUInteger line,
                                     NSString *reason) __attribute__((noreturn));

FOUNDATION_EXPORT void _XTExecuteExpectFailure(const char *file,
                                               NSUInteger line,
                                               NSString * _Nullable reason,
                                               BOOL strict,
                                               void (^block)(void));

FOUNDATION_EXPORT NSString *_XTFormatMessage(NSString *format, ...) NS_FORMAT_FUNCTION(1, 2);

/// 内部辅助：按 ObjC 类型编码格式化标量/指针/对象实际值（兼容 ObjC 与 ObjC++）。
FOUNDATION_EXPORT NSString *_XTFormatScalarValue(const char *typeEncoding, const void *valuePtr);

NS_ASSUME_NONNULL_END

// 变参分发：无描述时展开为 nil，有描述时走 NS_FORMAT_FUNCTION 编译期格式检查。
#define _XT_HAS_ARGS_IMPL(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, N, ...) N
#define _XT_HAS_ARGS(...) _XT_HAS_ARGS_IMPL(0, ##__VA_ARGS__, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0)
#define _XT_CONCAT_IMPL(a, b) a##b
#define _XT_CONCAT(a, b) _XT_CONCAT_IMPL(a, b)
#define _XT_OPT_MSG_0(...) ((NSString * _Nullable)nil)
#define _XT_OPT_MSG_1(fmt, ...) _XTFormatMessage((fmt), ##__VA_ARGS__)
#define _XT_OPT_MSG(...) _XT_CONCAT(_XT_OPT_MSG_, _XT_HAS_ARGS(__VA_ARGS__))(__VA_ARGS__)

#define _XT_FAIL_WITH(desc, ...) \
    _XTRecordAssertionFailure(__FILE__, (NSUInteger)__LINE__, (desc), _XT_OPT_MSG(__VA_ARGS__))

// ==================== 布尔 & 空值 ====================

#define XTAssert(expression, ...) do { \
    BOOL _xt_val = (BOOL)(expression); \
    if (!_xt_val) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssert(%s) failed", #expression]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertTrue(expression, ...) do { \
    BOOL _xt_val = (BOOL)(expression); \
    if (!_xt_val) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertTrue(%s) failed", #expression]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertFalse(expression, ...) do { \
    BOOL _xt_val = (BOOL)(expression); \
    if (_xt_val) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertFalse(%s) failed", #expression]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertNil(expression, ...) do { \
    id _xt_obj = (expression); \
    if (_xt_obj != nil) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNil(%s) failed: %@", #expression, _xt_obj]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertNotNil(expression, ...) do { \
    id _xt_obj = (expression); \
    if (_xt_obj == nil) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNotNil(%s) failed", #expression]), ##__VA_ARGS__); \
    } \
} while (0)

// ==================== 标量相等 & 精度 & 对象 ====================

#define XTAssertEqual(expression1, expression2, ...) do { \
    __typeof__(expression1) _xt_v1 = (expression1); \
    __typeof__(expression2) _xt_v2 = (expression2); \
    if (!(_xt_v1 == _xt_v2)) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertEqual(%s, %s) failed: (%@) is not equal to (%@)", \
                        #expression1, #expression2, \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v1)), (const void *)&_xt_v1), \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v2)), (const void *)&_xt_v2)]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertNotEqual(expression1, expression2, ...) do { \
    __typeof__(expression1) _xt_v1 = (expression1); \
    __typeof__(expression2) _xt_v2 = (expression2); \
    if (_xt_v1 == _xt_v2) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNotEqual(%s, %s) failed: (%@) is equal to (%@)", \
                        #expression1, #expression2, \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v1)), (const void *)&_xt_v1), \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v2)), (const void *)&_xt_v2)]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertEqualWithAccuracy(expression1, expression2, accuracy, ...) do { \
    double _xt_v1 = (double)(expression1); \
    double _xt_v2 = (double)(expression2); \
    double _xt_acc = fabs((double)(accuracy)); \
    if (isnan(_xt_v1) || isnan(_xt_v2) || fabs(_xt_v1 - _xt_v2) > _xt_acc) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertEqualWithAccuracy(%g, %g, accuracy=%g) failed", _xt_v1, _xt_v2, _xt_acc]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertNotEqualWithAccuracy(expression1, expression2, accuracy, ...) do { \
    double _xt_v1 = (double)(expression1); \
    double _xt_v2 = (double)(expression2); \
    double _xt_acc = fabs((double)(accuracy)); \
    if (!isnan(_xt_v1) && !isnan(_xt_v2) && fabs(_xt_v1 - _xt_v2) <= _xt_acc) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNotEqualWithAccuracy(%g, %g, accuracy=%g) failed", _xt_v1, _xt_v2, _xt_acc]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertEqualObjects(expression1, expression2, ...) do { \
    id _xt_o1 = (expression1); \
    id _xt_o2 = (expression2); \
    if (_xt_o1 != _xt_o2 && ![_xt_o1 isEqual:_xt_o2]) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertEqualObjects failed: (%@) is not equal to (%@)", _xt_o1, _xt_o2]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertNotEqualObjects(expression1, expression2, ...) do { \
    id _xt_o1 = (expression1); \
    id _xt_o2 = (expression2); \
    if (_xt_o1 == _xt_o2 || [_xt_o1 isEqual:_xt_o2]) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNotEqualObjects failed: (%@) is equal to (%@)", _xt_o1, _xt_o2]), ##__VA_ARGS__); \
    } \
} while (0)

// ==================== 比较 ====================

#define XTAssertGreaterThan(expression1, expression2, ...) do { \
    __typeof__(expression1) _xt_v1 = (expression1); \
    __typeof__(expression2) _xt_v2 = (expression2); \
    if (!(_xt_v1 > _xt_v2)) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertGreaterThan(%s, %s) failed: (%@) is not greater than (%@)", \
                        #expression1, #expression2, \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v1)), (const void *)&_xt_v1), \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v2)), (const void *)&_xt_v2)]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertGreaterThanOrEqual(expression1, expression2, ...) do { \
    __typeof__(expression1) _xt_v1 = (expression1); \
    __typeof__(expression2) _xt_v2 = (expression2); \
    if (!(_xt_v1 >= _xt_v2)) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertGreaterThanOrEqual(%s, %s) failed: (%@) is not greater than or equal to (%@)", \
                        #expression1, #expression2, \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v1)), (const void *)&_xt_v1), \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v2)), (const void *)&_xt_v2)]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertLessThan(expression1, expression2, ...) do { \
    __typeof__(expression1) _xt_v1 = (expression1); \
    __typeof__(expression2) _xt_v2 = (expression2); \
    if (!(_xt_v1 < _xt_v2)) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertLessThan(%s, %s) failed: (%@) is not less than (%@)", \
                        #expression1, #expression2, \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v1)), (const void *)&_xt_v1), \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v2)), (const void *)&_xt_v2)]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertLessThanOrEqual(expression1, expression2, ...) do { \
    __typeof__(expression1) _xt_v1 = (expression1); \
    __typeof__(expression2) _xt_v2 = (expression2); \
    if (!(_xt_v1 <= _xt_v2)) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertLessThanOrEqual(%s, %s) failed: (%@) is not less than or equal to (%@)", \
                        #expression1, #expression2, \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v1)), (const void *)&_xt_v1), \
                        _XTFormatScalarValue(@encode(__typeof__(_xt_v2)), (const void *)&_xt_v2)]), ##__VA_ARGS__); \
    } \
} while (0)

// ==================== 异常六种 ====================

#define XTAssertThrows(expression, ...) do { \
    BOOL _xt_threw = NO; \
    @try { (void)(expression); } \
    @catch (id _xt_e) { \
        if (_XTIsControlException(_xt_e)) { @throw _xt_e; } \
        _xt_threw = YES; \
    } \
    if (!_xt_threw) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertThrows(%s) failed: did not throw", #expression]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertThrowsSpecific(expression, exceptionClass, ...) do { \
    BOOL _xt_matched = NO; \
    id _xt_caught = nil; \
    @try { (void)(expression); } \
    @catch (id _xt_e) { \
        if (_XTIsControlException(_xt_e)) { @throw _xt_e; } \
        _xt_caught = _xt_e; \
        if ([_xt_e isKindOfClass:[exceptionClass class]]) { _xt_matched = YES; } \
    } \
    if (!_xt_matched) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertThrowsSpecific(%s, %s) failed: caught %@", #expression, #exceptionClass, _xt_caught ?: @"nothing"]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertThrowsSpecificNamed(expression, exceptionClass, exceptionName, ...) do { \
    BOOL _xt_matched = NO; \
    id _xt_caught = nil; \
    @try { (void)(expression); } \
    @catch (id _xt_e) { \
        if (_XTIsControlException(_xt_e)) { @throw _xt_e; } \
        _xt_caught = _xt_e; \
        if ([_xt_e isKindOfClass:[exceptionClass class]] && \
            [_xt_e isKindOfClass:[NSException class]] && \
            [[(NSException *)_xt_e name] isEqualToString:(exceptionName)]) { \
            _xt_matched = YES; \
        } \
    } \
    if (!_xt_matched) { \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertThrowsSpecificNamed(%s, %s, %@) failed: caught %@", #expression, #exceptionClass, (exceptionName), _xt_caught ?: @"nothing"]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertNoThrow(expression, ...) do { \
    @try { (void)(expression); } \
    @catch (id _xt_e) { \
        if (_XTIsControlException(_xt_e)) { @throw _xt_e; } \
        _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNoThrow(%s) failed: threw %@", #expression, _xt_e]), ##__VA_ARGS__); \
    } \
} while (0)

#define XTAssertNoThrowSpecific(expression, exceptionClass, ...) do { \
    @try { (void)(expression); } \
    @catch (id _xt_e) { \
        if (_XTIsControlException(_xt_e)) { @throw _xt_e; } \
        if ([_xt_e isKindOfClass:[exceptionClass class]]) { \
            _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNoThrowSpecific(%s, %s) failed: threw %@", #expression, #exceptionClass, _xt_e]), ##__VA_ARGS__); \
        } \
    } \
} while (0)

#define XTAssertNoThrowSpecificNamed(expression, exceptionClass, exceptionName, ...) do { \
    @try { (void)(expression); } \
    @catch (id _xt_e) { \
        if (_XTIsControlException(_xt_e)) { @throw _xt_e; } \
        if ([_xt_e isKindOfClass:[exceptionClass class]] && \
            [_xt_e isKindOfClass:[NSException class]] && \
            [[(NSException *)_xt_e name] isEqualToString:(exceptionName)]) { \
            _XT_FAIL_WITH(([NSString stringWithFormat:@"XTAssertNoThrowSpecificNamed(%s, %s, %@) failed: threw %@", #expression, #exceptionClass, (exceptionName), _xt_e]), ##__VA_ARGS__); \
        } \
    } \
} while (0)

// ==================== 流程控制 & 告警 & 预期失败 ====================

#define XTFail(...) do { \
    _XT_FAIL_WITH(@"XTFail", ##__VA_ARGS__); \
} while (0)

#define XTSkip(reason) do { \
    _XTRecordSkip(__FILE__, (NSUInteger)__LINE__, (reason)); \
} while (0)

#define XTSkipIf(expression, reason) do { \
    if ((BOOL)(expression)) { \
        _XTRecordSkip(__FILE__, (NSUInteger)__LINE__, (reason)); \
    } \
} while (0)

#define XTSkipUnless(expression, reason) do { \
    if (!(BOOL)(expression)) { \
        _XTRecordSkip(__FILE__, (NSUInteger)__LINE__, (reason)); \
    } \
} while (0)

#define XTWarn(fmt, ...) do { \
    _XTRecordWarning(__FILE__, (NSUInteger)__LINE__, _XTFormatMessage((fmt), ##__VA_ARGS__)); \
} while (0)

#define XTExpectFailure(reason, block) \
    _XTExecuteExpectFailure(__FILE__, (NSUInteger)__LINE__, (reason), YES, (block))

#define XTExpectFailureNonStrict(reason, block) \
    _XTExecuteExpectFailure(__FILE__, (NSUInteger)__LINE__, (reason), NO, (block))
