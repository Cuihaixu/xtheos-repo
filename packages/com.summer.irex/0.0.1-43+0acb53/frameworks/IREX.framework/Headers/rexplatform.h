/*
 * IREX — 逆向底座库(纯 C)
 * rexplatform.h —— 中心平台检测:从编译器内建宏推导 CPU 架构 / 位宽 / OS。
 * 全库平台分支只认这里的 REX_ARCH_* / REX_BITS_* / REX_OS_*,不散用 __aarch64__/__APPLE__ 等原始宏。
 * 每类恰好一个为 1。REX_OS_DARWIN 是 ios/macos/… 的伞宏。
 * 注:REX_HAVE_* 另留给"特性探针"(如 REX_HAVE_PTRAUTH),不用于平台/架构判定。
 */

#ifndef REX_PLATFORM_H
#define REX_PLATFORM_H

/* ---- CPU 架构:恰好一个为 1(arm64 双写 __arm64__/__aarch64__,兼顾 Apple 工具链)---- */
#if defined(__aarch64__) || defined(__arm64__) || defined(_M_ARM64)
#  define REX_ARCH_ARM64 1
#elif defined(__arm__) || defined(_M_ARM)
#  define REX_ARCH_ARM 1
#elif defined(__x86_64__) || defined(_M_X64)
#  define REX_ARCH_X64 1
#elif defined(__i386__) || defined(_M_IX86)
#  define REX_ARCH_X86 1
#else
#  error "rex: unsupported CPU architecture"
#endif

/* ---- 指针位宽:恰好一个为 1 ---- */
#if defined(__LP64__) || defined(_WIN64) || defined(REX_ARCH_ARM64) || defined(REX_ARCH_X64)
#  define REX_BITS_64 1
#else
#  define REX_BITS_32 1
#endif

/* ---- 操作系统:恰好一个为 1;REX_OS_DARWIN 为 Apple 平台伞宏。
       __ANDROID__ 必须排在 __linux__ 之前(Android 也定义 __linux__)---- */
#if defined(__APPLE__)
#  include <TargetConditionals.h>
#  define REX_OS_DARWIN 1
#  if TARGET_OS_IOS
#    define REX_OS_IOS 1
#  elif TARGET_OS_OSX
#    define REX_OS_MACOS 1
#  elif TARGET_OS_TV
#    define REX_OS_TVOS 1
#  elif TARGET_OS_WATCH
#    define REX_OS_WATCHOS 1
#  else
#    error "rex: unknown Apple platform"
#  endif
#elif defined(__ANDROID__)
#  define REX_OS_ANDROID 1
#  define REX_OS_LINUX 1
#elif defined(__linux__)
#  define REX_OS_LINUX 1
#elif defined(_WIN32)
#  define REX_OS_WINDOWS 1
#else
#  error "rex: unsupported operating system"
#endif

/* ---- 特性探针:有则为 1,无则不定义(与架构判定分开,见顶部注)---- */
#if defined(__arm64e__) || (defined(__has_feature) && __has_feature(ptrauth_calls))
#  define REX_HAVE_PTRAUTH 1
#endif

#endif /* REX_PLATFORM_H */
