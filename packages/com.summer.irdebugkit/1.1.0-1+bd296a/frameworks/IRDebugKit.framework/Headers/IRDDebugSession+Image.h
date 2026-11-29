//
//  IRDDebugSession+Image.h
//  IRDebugKit
//

#import <IRDebugKit/IRDDebugSession.h>

NS_ASSUME_NONNULL_BEGIN

@interface IRDImageInfo : NSObject
@property (nonatomic, readonly) NSUInteger index;
@property (nonatomic, readonly, copy) NSString *name;
@property (nonatomic, readonly, copy) NSString *path;
@property (nonatomic, readonly, copy) NSString *arch;
@property (nonatomic, readonly, copy, nullable) NSString *uuid;
@property (nonatomic, readonly) uint64_t base;
@property (nonatomic, readonly) int64_t slide;
@property (nonatomic, readonly, getter=isMainExecutable) BOOL mainExecutable;
@property (nonatomic, readonly, getter=isAppModule) BOOL appModule;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDImageAddressMatch : NSObject
@property (nonatomic, readonly) uint64_t address;
@property (nonatomic, readonly) IRDImageInfo *image;
@property (nonatomic, readonly) uint64_t offset;
@property (nonatomic, readonly) uint64_t fileVMAddress;
- (NSString *)formattedDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

@interface IRDSymbolLookupResult : NSObject
@property (nonatomic, readonly) uint64_t resolvedAddress;
@property (nonatomic, readonly, copy) NSString *formattedDescription;
@property (nonatomic, readonly, copy) NSDictionary<NSString *, id> *dictionaryRepresentation;
@end

@interface IRDImageLoadResult : NSObject
@property (nonatomic, readonly) BOOL loaded;
@property (nonatomic, readonly, copy) NSString *path;
@property (nonatomic, readonly) uint64_t handle;
@property (nonatomic, readonly, nullable) IRDImageInfo *image;
@property (nonatomic, readonly, copy, nullable) NSString *dlerrorMessage;
- (NSString *)formattedDescription;
- (NSDictionary<NSString *, id> *)dictionaryRepresentation;
@end

/// 远程动态库加载模式。
typedef NS_ENUM(NSInteger, IRDImageLoadMode) {
    /// 常规远程 dlopen（默认，已支持）。
    IRDImageLoadModeDlopen = 0,
    /// 无痕内存映射加载（不进 dyld image list；待 IRemoteKit irk-w1p 落地后透传接入）。
    IRDImageLoadModeMap    = 1,
};

@interface IRDDebugSession (Image)

- (NSArray<IRDImageInfo *> *)listImagesMatching:(nullable NSString *)pattern appOnly:(BOOL)appOnly;

- (nullable IRDImageAddressMatch *)imageContainingAddress:(uint64_t)address error:(NSError **)error;

- (nullable IRDSymbolLookupResult *)lookupAddressExpression:(NSString *)expression
                                                    inImage:(nullable NSString *)imageName
                                            resolvedAddress:(uint64_t * _Nullable)outAddress
                                                      error:(NSError **)error;

- (nullable IRDImageLoadResult *)loadImageAtPath:(NSString *)path error:(NSError **)error;

/// 远程 dlopen 加载动态库；支持 lazy (RTLD_LAZY，默认 RTLD_NOW) 与 global (RTLD_GLOBAL)，并在 RootHide 下自动回退 jbroot 路径。
- (nullable IRDImageLoadResult *)loadImageAtPath:(NSString *)path
                                            lazy:(BOOL)lazy
                                          global:(BOOL)global
                                           error:(NSError **)error;

/// 统一动态库加载入口：支持按 IRDImageLoadMode 切换 dlopen 与未来的无痕 map 内存映射加载。
- (nullable IRDImageLoadResult *)loadImageAtPath:(NSString *)path
                                            mode:(IRDImageLoadMode)mode
                                            lazy:(BOOL)lazy
                                          global:(BOOL)global
                                           error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
