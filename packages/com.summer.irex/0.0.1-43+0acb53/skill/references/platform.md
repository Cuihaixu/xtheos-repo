# 平台检测宏（`rexplatform.h`）

`#include <IREX/rexplatform.h>`（已由 `rexdefs.h` 自动包含）集中提供编译器平台/架构/位宽/OS/特性探针宏。全库分支只认这组宏，不散用 `__aarch64__` / `__APPLE__` 等原始编译器宏。

---

## 1. 宏分组（每类互斥，恰好一个为 `1`）

| 类别 | 宏 | 说明 |
|---|---|---|
| **CPU 架构** | `REX_ARCH_ARM64` / `REX_ARCH_ARM` / `REX_ARCH_X64` / `REX_ARCH_X86` | `REX_ARCH_ARM64` 同时兼容 `__aarch64__` 与 `__arm64__` |
| **指针位宽** | `REX_BITS_64` / `REX_BITS_32` | 64 位或 32 位地址空间 |
| **操作系统** | `REX_OS_IOS` / `REX_OS_MACOS` / `REX_OS_TVOS` / `REX_OS_WATCHOS` / `REX_OS_ANDROID` / `REX_OS_LINUX` / `REX_OS_WINDOWS` | Apple 平台额外定义伞宏 `REX_OS_DARWIN = 1`；Android 额外定义 `REX_OS_LINUX = 1` |

---

## 2. 特性探针（有则定义为 `1`，无则未定义）

- `REX_HAVE_PTRAUTH`：当前编译切片启用了 ARM64e Pointer Authentication（`__arm64e__` 或 `__has_feature(ptrauth_calls)`）。
  - 注意：**用 `#if REX_HAVE_PTRAUTH`（或 `#ifdef`）判断 PAC 能力，不要用 `REX_ARCH_ARM64` 替代**。
  - 在 `arm64e` 切片下对函数指针做地址比对或传给底层引擎时，需按需做 `ptrauth_strip`。
