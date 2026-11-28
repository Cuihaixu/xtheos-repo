//
//  XTTest.h
//  XTTest
//
//  设备端测试库主入口（CLI 侧，强依赖 XTCommand 与 XTTestRemote）。
//

#import <Foundation/Foundation.h>

//! Project version number for XTTest.
FOUNDATION_EXPORT double XTTestVersionNumber;

//! Project version string for XTTest.
FOUNDATION_EXPORT const unsigned char XTTestVersionString[];

#import <XTTestRemote/XTTestRemote.h>
#import <XTTest/XTTestSpec.h>
#import <XTTest/XTTestCase.h>
#import <XTTest/XTTestObservation.h>
#import <XTTest/XTTestRunner.h>
#import <XTTest/XTTestCommand.h>
