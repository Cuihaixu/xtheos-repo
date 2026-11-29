//
//  IRDTypes.h
//  IRDebugKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

FOUNDATION_EXPORT NSErrorDomain const IRDErrorDomain;

typedef NS_ENUM(NSInteger, IRDErrorCode) {
    IRDErrorInvalidArgument = 1,
    IRDErrorSessionOpenFailed = 2,
    IRDErrorNotFound = 3,
    IRDErrorRemoteCallFailed = 4,
    IRDErrorIOFailed = 5,
    IRDErrorLimitExceeded = 6,
};

FOUNDATION_EXPORT NSError *IRDMakeError(IRDErrorCode code, NSString *message);
FOUNDATION_EXPORT BOOL IRDParseHexAddress(NSString * _Nullable raw, uint64_t * _Nullable outAddress);

NS_ASSUME_NONNULL_END
