//
//  IRDDebugSession+Thread.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDThreadResult : NSObject
@property (nonatomic, readonly, copy) NSString *textOutput;
@property (nonatomic, readonly, copy) NSDictionary<NSString *, id> *dictionaryRepresentation;
@end

@interface IRDDebugSession (Thread)

- (nullable IRDThreadResult *)listThreadsWithFilter:(nullable NSString *)filter
                                     includeWorkers:(BOOL)includeWorkers
                                              error:(NSError **)error;

- (nullable IRDThreadResult *)threadStateForSpec:(nullable NSString *)threadSpec
                                  includeWorkers:(BOOL)includeWorkers
                                           error:(NSError **)error;

- (nullable IRDThreadResult *)suspendThreadSpec:(nullable NSString *)threadSpec
                                          error:(NSError **)error;

- (nullable IRDThreadResult *)resumeThreadSpec:(nullable NSString *)threadSpec
                                         error:(NSError **)error;

- (nullable IRDThreadResult *)backtraceForThreadSpec:(nullable NSString *)threadSpec
                                           maxFrames:(NSUInteger)maxFrames
                                               error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
