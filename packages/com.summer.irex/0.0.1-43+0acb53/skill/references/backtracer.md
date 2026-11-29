# 多引擎调用栈回溯（`rexbacktracer.h`）

`#include <IREX/rexbacktracer.h>` 提供多引擎、支持跨线程与寄存器现场的调用栈回溯，与 `rexsymbol` 解耦（回溯只产地址链，符号化按需走 `rexsymbol`）。最大深度 `REX_MAX_BACKTRACE_DEPTH = 128`。

---

## 1. 便利接口（90% 场景一行搞定）

```c
/* tid = 0 表示当前线程；返回值由线程局部缓冲持有，勿 free，下次同类调用会被覆写 */
const RexBacktrace *rex_thread_backtrace(RexThreadId tid);
const rchar *const *rex_thread_backtrace_symbols(RexThreadId tid); /* NULL 结尾，等价 callStackSymbols */
```

---

## 2. 自定义多引擎单例

全部引擎均为**进程单例（严禁 free）**，引擎不可用时返回 `NULL`：

| 获取函数 | 引擎特性 | 支持目标 |
|---|---|---|
| `rex_backtracer_obtain_accurate()` | compact-unwind / fp 精确解帧，无假帧，遇无 fp 帧截断 | 任意线程 / `RexCpuContext` |
| `rex_backtracer_obtain_fuzzy()` | 扫栈猜测，不截断，可能含假帧 | 任意线程 / `RexCpuContext` |
| `rex_backtracer_obtain_fp()` | 纯读 FP 链，**alloc-safe**（可在 malloc hook / 挂起线程安全调用） | 任意线程 / `RexCpuContext` |
| `rex_backtracer_obtain_nsthread()` | Foundation `callStackReturnAddresses` | **仅当前线程**（跨线程或 `generate_context` 均返 `false`） |

### 生成调用栈

```c
/* 按线程回溯（tid = 0 表当前线程） */
rbool rex_backtracer_generate_thread(const RexBacktracer *self,
    RexThreadId tid, REX_OUT RexBacktrace *output);

/* 按寄存器现场回溯（如异常/断点/Trace 回调里的 RexCpuContext） */
rbool rex_backtracer_generate_context(const RexBacktracer *self,
    const RexCpuContext *cpu_context, REX_OUT RexBacktrace *output);
```

---

## 3. 最小示例

```c
const RexBacktracer *bt = rex_backtracer_obtain_accurate();
RexBacktrace out = { 0 };
if (bt != NULL && rex_backtracer_generate_thread(bt, 0, &out)) {
  for (ruint32 i = 0; i < out.len; i++) {
    RexSymbol sym = { 0 };
    if (rex_symbol_from_address(out.frames[i], &sym)) {
      rchar line[512];
      rex_symbol_format(&sym, line, sizeof(line));
      printf("#%u %s\n", i, line);
    }
  }
}
```
