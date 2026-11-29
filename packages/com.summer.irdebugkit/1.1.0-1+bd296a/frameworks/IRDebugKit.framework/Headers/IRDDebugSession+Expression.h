//
//  IRDDebugSession+Expression.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDExpressionRequest : NSObject
@property (nonatomic, copy) NSString *expression;
@property (nonatomic) BOOL printObject;
@property (nonatomic) BOOL onMainThread;
@property (nonatomic, copy, nullable) NSString *threadSpec;
@property (nonatomic, copy, nullable) NSString *imageName;
@end

@interface IRDExpressionResult : NSObject
@property (nonatomic, readonly, copy) NSString *formattedOutput;
@property (nonatomic, readonly, copy) NSDictionary<NSString *, id> *dictionaryRepresentation;
@end

@interface IRDDebugSession (Expression)

- (nullable IRDExpressionResult *)evaluateExpression:(IRDExpressionRequest *)request
                                               error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
