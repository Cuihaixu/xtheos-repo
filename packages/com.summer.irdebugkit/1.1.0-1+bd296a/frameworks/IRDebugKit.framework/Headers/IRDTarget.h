//
//  IRDTarget.h
//  IRDebugKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, IRDTargetKind) {
    IRDTargetKindPID = 0,
    IRDTargetKindProcessName = 1,
};

@interface IRDTarget : NSObject

@property (nonatomic, readonly) IRDTargetKind kind;
@property (nonatomic, readonly) pid_t pid;
@property (nonatomic, readonly, copy, nullable) NSString *processName;
@property (nonatomic, readonly, copy) NSString *displayName;

+ (instancetype)targetWithPID:(pid_t)pid;
+ (instancetype)targetWithProcessName:(NSString *)processName;
+ (nullable instancetype)targetWithIdentifier:(NSString *)identifier error:(NSError **)error;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
