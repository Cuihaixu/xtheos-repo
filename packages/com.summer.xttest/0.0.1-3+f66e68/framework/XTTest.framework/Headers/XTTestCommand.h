//
//  XTTestCommand.h
//  XTTest
//
//  将 XTTest 测试命令族（run / list / info / check / exportcache）装配到 XTCommand 上。
//

#import <Foundation/Foundation.h>
#import <XTTest/XTTestRunner.h>

@class XTCommand;

NS_ASSUME_NONNULL_BEGIN

@interface XTTestCommand : NSObject

/// 将测试命令族挂为根命令的一个子命令（默认名 @"test"，设为 system=YES、agentVisible=NO）。
+ (XTCommand *)attachToCommand:(XTCommand *)rootCommand
                  asSubcommand:(nullable NSString *)subcommandName;

/// 将测试命令族直接挂在根命令上（供专门的测试命令行工具，如 `aatest` 直接运行）。
+ (void)attachAsRoot:(XTCommand *)rootCommand;

/// 导出当前进程测试用例的 --xt-describe 合并载荷字典（含 testEntry / modules / tests / errors）。
+ (NSDictionary<NSString *, id> *)describePayloadForRoot:(XTCommand *)rootCommand
                                               testEntry:(NSArray<NSString *> *)testEntry;

@end

NS_ASSUME_NONNULL_END
