//
//  XTTestRemote.h
//  XTTestRemote
//
//  XTTest 底层共享库与 Tweak 侧远程测试库（仅依赖 Foundation 与 Conduit）。
//

#import <Foundation/Foundation.h>

//! Project version number for XTTestRemote.
FOUNDATION_EXPORT double XTTestRemoteVersionNumber;

//! Project version string for XTTestRemote.
FOUNDATION_EXPORT const unsigned char XTTestRemoteVersionString[];

#import <XTTestRemote/XTTestTypes.h>
#import <XTTestRemote/XTTestExpectation.h>
#import <XTTestRemote/XTAssert.h>
#import <XTTestRemote/XTRemoteCase.h>
#import <XTTestRemote/XTTestRuntime.h>
