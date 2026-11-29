# Hook、插桩、补丁与符号重绑定（`IREX.h`）

`#include <IREX/IREX.h>`（或 `#import <IREX/IREX.h>`）是 IREX 伞头，会自动包含全部 9 个子头，并直接提供版本查询、Dobby inline hook / instrument / code patch，以及 fishhook 符号重绑定接口。

---

## 1. 库版本

```c
const rchar *rex_version(void);       /* 借用串，勿 free */
const rchar *rex_dobby_get_version(void);
```

---

## 2. Dobby Inline Hook / Instrument / Code Patch

### 核心接口

| 函数 | 作用 | 返回值 |
|---|---|---|
| `rex_dobby_hook(address, fake_func, &origin_func)` | Inline hook 目标函数，`origin_func` 输出原函数跳板（可 `NULL`） | `rbool` |
| `rex_dobby_instrument(address, pre_handler)` | 指令级前置插桩，`pre_handler` 收可写 `RexDobbyRegisterContext *` | `rbool` |
| `rex_dobby_enable_instrument(address)` | 重新启用已禁用的插桩点 | `rbool` |
| `rex_dobby_disable_instrument(address)` | 临时禁用插桩点（不销毁） | `rbool` |
| `rex_dobby_code_patch(address, buffer, buffer_size)` | 运行时改写代码页字节（自动处理页权限与缓存刷新） | `rbool` |
| `rex_dobby_destroy(address)` | 卸载 `address` 上的 hook / instrument | `rbool` |
| `rex_dobby_symbol_resolver(image_name, symbol_name)` | Dobby 侧按镜像名（可 `NULL`）和符号名解析地址 | `rpointer` |
| `rex_dobby_set_near_trampoline(enable)` | 开关近跳板模式 | `void` |
| `rex_dobby_register_alloc_near_code_callback(handler)` | 自定义近跳板代码页分配器 | `void` |
| `rex_dobby_set_options(enable_near, alloc_cb)` | 一次性设置近跳板与分配回调 | `void` |

### `RexDobbyRegisterContext`（ARM64）

```c
typedef void (*RexDobbyInstrumentFunc)(rpointer address, RexDobbyRegisterContext *context);
```

ARM64 布局字段：
- `raw_lr`：原始未改动调用者返回地址
- `sp`、`nzcv`、`fp`、`lr`
- `general.x[29]` / `general.regs.x0..x28`
- `floating.q[32]` / `floating.regs.q0..q31`（每项为 `RexDobbyFpReg`：`q`/`d.d1..d2`/`f.f1..f4`；注意 `q8..q31` 仅在开启完整 FP 保存时有效）

**注意点**：
- 在 `pre_handler` 中修改 `context->general.regs.x0`、`context->nzcv` 等会直接回写生效。
- 业务代码应优先用 `rex_symbol_find` / `rex_module_find_symbol_by_name` 查符号，避免把 `rex_dobby_symbol_resolver` 当通用符号器。

### 最小示例

```c
static int (*orig_add)(int, int);
static int fake_add(int a, int b) {
  return orig_add(a, b) + 1;
}

rpointer target = rex_dobby_symbol_resolver(NULL, "my_add");
if (target != NULL) {
  rex_dobby_hook(target, (rpointer)fake_add, (rpointer *)&orig_add);
}
```

---

## 3. 符号重绑定（GOT / Lazy Pointer Rebind）

对标 fishhook，支持**全局重绑定**与**按调用方/被调方模块过滤的局部重绑定**，且支持按句柄精准恢复（`rex_unbind_symbol`）。

### 核心类型与接口

```c
typedef enum {
  REX_HOOK_OK                =  0,
  REX_HOOK_SYMBOL_NOT_FOUND  = -1,
  REX_HOOK_SCOPE_UNSUPPORTED = -2,
  REX_HOOK_WRONG_ARGUMENT    = -3,
  REX_HOOK_BACKEND_FAILED    = -4,
  REX_HOOK_PARTIAL           = -5,
} RexHookResult;

typedef enum {
  REX_MODULE_CALLER,
  REX_MODULE_CALLEE,
} RexModuleKind;

/* 返回 true 表示命中该模块，执行重绑定；NULL 表示全局 */
typedef rbool (*RexRebindFilterFunc)(RexModuleKind kind,
    const rchar *module, const rchar *symbol, rpointer user_data);

struct _RexRebinding {
  REX_IN  const rchar *symbol;         /* 符号名，不含前导下划线也可以（按实际绑定表匹配） */
  REX_IN  rpointer replacement;
  REX_IN  RexRebindFilterFunc filter;  /* NULL = 全局 */
  REX_IN  rpointer user_data;
  REX_OUT rpointer original;           /* 原函数指针 */
  REX_OUT RexRebind *hook;             /* 供 rex_unbind_symbol 撤销的句柄 */
  REX_OUT RexHookResult result;        /* 单条结果 */
};

RexHookResult rex_rebind_symbols(RexRebinding rebindings[], ruint32 count);
RexHookResult rex_unbind_symbol(RexRebind *self);
```

### 最小示例（按调用方模块过滤）

```c
static rbool only_main_app(RexModuleKind kind, const rchar *module,
    const rchar *symbol, rpointer user_data) {
  (void)symbol; (void)user_data;
  return (kind == REX_MODULE_CALLER) && (module != NULL) && (strstr(module, "MyApp") != NULL);
}

RexRebinding item = {
  .symbol = "open",
  .replacement = (rpointer)my_open,
  .filter = only_main_app,
};
if (rex_rebind_symbols(&item, 1) == REX_HOOK_OK) {
  /* item.original 为原函数，item.hook 可传给 rex_unbind_symbol 恢复 */
}
```
