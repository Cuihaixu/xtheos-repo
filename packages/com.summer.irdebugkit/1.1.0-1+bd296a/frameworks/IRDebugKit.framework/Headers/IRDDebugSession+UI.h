//
//  IRDDebugSession+UI.h
//  IRDebugKit
//

#import <CoreGraphics/CoreGraphics.h>
#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDUIVCHierarchyResult : NSObject
@property (nonatomic, readonly) uint64_t windowAddress;
@property (nonatomic, readonly) uint64_t rootViewControllerAddress;
@property (nonatomic, readonly, copy) NSString *rawHierarchy;
@property (nonatomic, readonly) BOOL transitioning;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *nodes;
- (NSString *)formattedDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDUIViewTreeRequest : NSObject
/// 子树根视图地址（0 = 活动窗口）
@property (nonatomic) uint64_t rootAddress;
/// --raw：直接返回原生 recursiveDescription 文本（不转换坐标/不解析）
@property (nonatomic) BOOL rawMode;
/// --visible：仅显示屏幕内可见视图
@property (nonatomic) BOOL visibleOnly;
/// --text-only：仅显示带文字（或带 ax 标签）的视图
@property (nonatomic) BOOL textOnly;
/// --ax：附加解析 accessibilityLabel
@property (nonatomic) BOOL includeAccessibilityLabels;
/// --flat：平铺编号输出（带 center 坐标）
@property (nonatomic) BOOL flatLayout;
/// --depth：最大展开深度（< 0 表示不限）
@property (nonatomic) NSInteger maxDepth;
/// --filter：按类名 / 文字 / ax 标签过滤（忽略大小写）
@property (nonatomic, copy, nullable) NSString *filter;
+ (instancetype)defaultRequest;
@end

@interface IRDUIViewNode : NSObject
@property (nonatomic, readonly) NSUInteger index;
@property (nonatomic, readonly) NSInteger depth;
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly, copy) NSString *className;
@property (nonatomic, readonly) CGRect screenFrame;
@property (nonatomic, readonly) CGPoint center;
@property (nonatomic, readonly) BOOL hidden;
@property (nonatomic, readonly) BOOL visible;
@property (nonatomic, readonly, copy, nullable) NSString *text;
@property (nonatomic, readonly, copy, nullable) NSString *accessibilityLabel;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDUIViewTreeResult : NSObject
@property (nonatomic, readonly) uint64_t rootAddress;
@property (nonatomic, readonly, copy) NSString *rootClassName;
@property (nonatomic, readonly, copy) NSString *tree;
@property (nonatomic, readonly, getter=isRawMode) BOOL rawMode;
@property (nonatomic, readonly) CGSize windowSize;
@property (nonatomic, readonly) NSUInteger totalCount;
@property (nonatomic, readonly) NSUInteger visibleCount;
@property (nonatomic, readonly, copy) NSArray<IRDUIViewNode *> *nodes;
- (NSString *)formattedDescriptionFlat:(BOOL)flat;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDUIHitChainResult : NSObject
@property (nonatomic, readonly) BOOL hit;
@property (nonatomic, readonly) CGPoint point;
@property (nonatomic, readonly) uint64_t windowAddress;
@property (nonatomic, readonly, copy) NSString *windowClassName;
@property (nonatomic, readonly, copy) NSString *vcStack;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *chain;
- (NSString *)formattedDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDUIScreenshotResult : NSObject
@property (nonatomic, readonly, copy) NSString *path;
@property (nonatomic, readonly) NSUInteger byteCount;
@property (nonatomic, readonly) double elapsedMs;
@property (nonatomic, readonly, copy, nullable) NSString *base64Data;
- (NSString *)formattedDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

typedef NS_ENUM(NSInteger, IRDUIWatchMode) {
    IRDUIWatchModeHitChain = 0,
    IRDUIWatchModeVC       = 1,
};

@interface IRDUIWatchRequest : NSObject
/// 监控源：hit-chain（默认，响应链）| vc（pvc 完整控制器层级）
@property (nonatomic) IRDUIWatchMode mode;
/// hit-chain 探测点（useCenter=YES 时忽略）
@property (nonatomic) CGPoint point;
@property (nonatomic) BOOL useCenter;
/// --full：显示完整响应链/VC 树并标记 + 新增节点；NO 为精简 diff 模式
@property (nonatomic) BOOL fullOutput;
/// --all：不去重，每轮采样均输出
@property (nonatomic) BOOL emitAll;
/// --interval：采样间隔（毫秒，默认 500）
@property (nonatomic) NSUInteger intervalMs;
/// -c / --count：最多输出 N 次事件后退出（0=不限）
@property (nonatomic) NSUInteger maxCount;
/// -d / --duration：最长监控秒数（0=不限）
@property (nonatomic) double durationSeconds;
+ (instancetype)defaultRequest;
@end

@interface IRDUIWatchEvent : NSObject
@property (nonatomic, readonly) NSUInteger seq;
@property (nonatomic, readonly, copy) NSString *kind;
@property (nonatomic, readonly) NSTimeInterval timestamp;
@property (nonatomic, readonly, copy) NSString *modeName;
@property (nonatomic, readonly, copy) NSString *vcStack;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *nodes;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *addedNodes;
@property (nonatomic, readonly, copy) NSArray<NSDictionary<NSString *, id> *> *removedNodes;
@property (nonatomic, readonly, copy) NSString *formattedText;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDDebugSession (UI)

- (nullable IRDUIVCHierarchyResult *)fetchViewControllerHierarchy:(NSError **)error;

/// address == 0 时从活动窗口出发（默认返回结构化视图树）。
- (nullable IRDUIViewTreeResult *)fetchViewTreeAtAddress:(uint64_t)address error:(NSError **)error;

/// 按请求选项获取视图树（支持 --raw / --visible / --text-only / --ax / --flat / --depth / --filter）。
- (nullable IRDUIViewTreeResult *)fetchViewTreeWithRequest:(IRDUIViewTreeRequest *)request error:(NSError **)error;

/// useCenter == YES 时忽略 point，自动取活动窗口中心点。
- (nullable IRDUIHitChainResult *)hitTestAtPoint:(CGPoint)point
                                       useCenter:(BOOL)useCenter
                                           error:(NSError **)error;

/// 实时监控界面响应链或 VC 层级变化；返回停止原因（@"completed" | @"timeout" | @"interrupted"），失败返回 nil。
- (nullable NSString *)watchUIWithRequest:(IRDUIWatchRequest *)request
                               shouldStop:(BOOL (^ _Nullable)(void))shouldStop
                                  onEvent:(BOOL (^)(IRDUIWatchEvent *event))onEvent
                                    error:(NSError **)error;

/// 无痕全屏截屏（不依赖目标进程，走 CHRTouchCaptureScreen；path 须位于 /var/mobile/ 下，nil 默认 /var/mobile/Media/idg_screen.png）。
+ (nullable IRDUIScreenshotResult *)captureScreenshotToPath:(nullable NSString *)path
                                              includeBase64:(BOOL)includeBase64
                                                      error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
