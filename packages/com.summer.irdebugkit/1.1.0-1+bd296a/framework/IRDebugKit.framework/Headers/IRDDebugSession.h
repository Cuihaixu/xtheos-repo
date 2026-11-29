//
//  IRDDebugSession.h
//  IRDebugKit
//

#import <Foundation/Foundation.h>
#import <IRDebugKit/IRDTarget.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDDebugSession : NSObject

@property (nonatomic, readonly) IRDTarget *target;
@property (nonatomic, readonly) pid_t pid;
@property (nonatomic, readonly, copy, nullable) NSString *runID;
@property (nonatomic, readonly, getter=isOpen) BOOL open;
@property (nonatomic) uint32_t defaultTimeoutMs;

+ (nullable instancetype)openWithTarget:(IRDTarget *)target
                              timeoutMs:(uint32_t)timeoutMs
                                  error:(NSError **)error;

- (void)close;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
