# 基础类型与通用结构（`rexdefs.h`）

`#include <IREX/rexdefs.h>` 定义 IREX 全部基础标量类型、地址/范围/页保护类型、通用 CPU 寄存器上下文以及导出/标注宏。

---

## 1. 宏与方向标注

| 宏 | 含义 |
|---|---|
| `REX_API` | 导出可见性标注（消费方展开为空） |
| `REX_IN` / `REX_OUT` | 参数/结构体字段方向标注（展开为空，仅文档语义） |
| `REX_CONSTRUCTOR(name)` | 展开为 `__attribute__((constructor)) static void name(void)` |
| `REX_ADDRESS(a)` | 任意指针/整数转 `RexAddress`（`ruint64`） |
| `REX_POINTER(a)` / `REX_CONSTPOINTER(a)` | `RexAddress` 转 `rpointer` / `rconstpointer` |
| `REX_ADDRESS_MAX` | `UINT64_MAX` |

---

## 2. 标量类型

- `rchar` / `rbool` / `rfloat` / `rdouble`
- `rint8` `ruint8` `rint16` `ruint16` `rint32` `ruint32` `rint64` `ruint64`
- `rint128` `ruint128`（仅 `__SIZEOF_INT128__` 可用时定义）
- `rsize`（`size_t`）、`ruintptr`（`uintptr_t`）、`rpointer`（`void *`）、`rconstpointer`（`const void *`）
- `RexAddress`（`ruint64`）、`RexThreadId`（`ruint64`）

---

## 3. 跨模块通用结构

### `RexMemoryRange` & `RexPageProtection`

```c
struct _RexMemoryRange {
  RexAddress base;  /* 起始地址 */
  rsize size;       /* 字节长度，区间为 [base, base + size) */
};

enum {
  REX_PAGE_NO_ACCESS = 0,
  REX_PAGE_READ      = 1 << 0,
  REX_PAGE_WRITE     = 1 << 1,
  REX_PAGE_EXECUTE   = 1 << 2,
};
```

### `RexCpuContext`（ARM64，供 `rexprocess` / `rexexceptor` / `rexbacktracer` / `rextrace` 共用）

```c
union _RexVectorReg {
  ruint8 q[16];
  rdouble d;
  rfloat s;
  ruint16 h;
  ruint8 b;
};

struct _RexCpuContext {
  ruint64 pc;
  ruint64 sp;
  ruint64 nzcv;
  ruint64 x[29];    /* X0..X28 */
  ruint64 fp;       /* X29 */
  ruint64 lr;       /* X30 */
  RexVectorReg v[32];
};
```

**注意点**：
- `arm64e` 下 `pc`/`lr` 等字段保留原值（可能带 PAC 签名），是否 strip 由消费方决定。
- 与 `RexDobbyRegisterContext` 布局**不同**，切勿直接强转互换。
