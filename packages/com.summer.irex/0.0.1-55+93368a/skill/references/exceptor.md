# 异常拦截与原生 Try/Catch（`rexexceptor.h`）

`#include <IREX/rexexceptor.h>` 提供进程级原生异常/信号拦截（Mach 异常端口）与 `setjmp` 式 `try/catch` 保护作用域，同时也是 `rexprocess` 硬件断点的派发底座。

---

## 1. 单例与模式

```c
RexExceptor *rex_exceptor_obtain(void);     /* 进程单例，严禁 free */
void rex_exceptor_set_mode(RexExceptorMode mode);
```

| `RexExceptorMode` | 含义 |
|---|---|
| `REX_EXCEPTOR_MODE_FULL` | handler + try/catch 全开（默认） |
| `REX_EXCEPTOR_MODE_HANDLER_ONLY` | 只走异常 handler，不接管 try/catch |
| `REX_EXCEPTOR_MODE_OFF` | 关闭并卸载异常端口 |

---

## 2. 进程级异常 Handler

```c
/* 返回 true = 已处理（修改 details->context 后放行）；false = 透传下一 handler 或系统默认 */
typedef rbool (*RexExceptionHandler)(RexExceptionDetails *details, rpointer user_data);

void rex_exceptor_add(RexExceptor *self, RexExceptionHandler func, rpointer user_data);
void rex_exceptor_remove(RexExceptor *self, RexExceptionHandler func, rpointer user_data);

/* iOS Block 版 */
void rex_exceptor_add_b(RexExceptor *self, RexExceptionBlock block);
void rex_exceptor_remove_b(RexExceptor *self, RexExceptionBlock block);

rbool rex_exceptor_has_scope(RexExceptor *self, RexThreadId thread_id);
const rchar *rex_exception_type_to_string(RexExceptionType type); /* 静态串，勿 free */
```

### `RexExceptionDetails` 关键字段

- `thread_id`、`type`（`ABORT` / `ACCESS_VIOLATION` / `GUARD_PAGE` / `ILLEGAL_INSTRUCTION` / `STACK_OVERFLOW` / `ARITHMETIC` / `BREAKPOINT` / `SINGLE_STEP` / `SYSTEM`）
- `address`：出错指令 PC
- `memory.operation` / `memory.address`：仅 `ACCESS_VIOLATION` / `GUARD_PAGE` 有意义
- `context`（`RexCpuContext`）：**可修改，返回 `true` 后回写生效**

---

## 3. 原生 Try/Catch 作用域（安全探测内存防崩溃）

```c
RexExceptor *exc = rex_exceptor_obtain();
RexExceptorScope scope;
if (rex_exceptor_try(exc, &scope)) {
  /* 可能触发 BAD_ACCESS / SIGBUS 的试探性读取 */
  volatile ruint64 v = *(const ruint64 *)maybe_bad_ptr;
  (void)v;
  rex_exceptor_catch(exc, &scope); /* 正常路径务必退出作用域 */
} else {
  /* 崩了会跳到这里，scope.exception 含出错详情，进程不挂 */
  printf("caught %s at 0x%llx\n",
      rex_exception_type_to_string(scope.exception.type),
      scope.exception.memory.address);
}
```

**注意点**：
- 正常执行完 `try` 块后必须调用 `rex_exceptor_catch(exc, &scope)` 弹出作用域栈，否则作用域指针悬空会导致后续异常跳到已销毁栈帧。
- `try` 块内跨 `setjmp` 使用的局部变量应加 `volatile`。
