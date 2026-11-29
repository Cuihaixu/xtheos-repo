# 任意地址归属判定（`rexmemorylookup.h`）

`#include <IREX/rexmemorylookup.h>` 按固定仲裁顺序判定任意虚拟地址归属：**栈 → 镜像 → 共享缓存 → 堆 → VM**，先命中即返回；也可按类别单独查询。

---

## 1. 统一仲裁与分类查询

```c
/* 仲裁顺序：STACK(1) -> IMAGE(2) -> SHARED_CACHE(3) -> HEAP(4) -> VM(5) */
rbool rex_memory_lookup(RexAddress address, REX_OUT RexMemoryLookup *output);

/* 单类直查 */
rbool rex_memory_lookup_stack(RexAddress address, RexStackLookupMask mask, REX_OUT RexStackLookup *output);
rbool rex_memory_lookup_image(RexAddress address, REX_OUT RexModuleLookup *output);
rbool rex_memory_lookup_heap(RexAddress address, REX_OUT RexHeapLookup *output);
rbool rex_memory_lookup_vm(RexAddress address, REX_OUT RexVmLookup *output);
```

### 命中详情（`RexMemoryLookup`）

- `kind == REX_MEMORY_KIND_STACK` → `detail.stack`：`base`/`size`/`thread_id`/`frame_pc`/`backtrace[]`/`is_current`/`is_main`
- `kind == REX_MEMORY_KIND_IMAGE` 或 `REX_MEMORY_KIND_SHARED_CACHE` → `detail.image`（直接复用 `RexModuleLookup`，共享缓存合并区时 `module` 可能为 `NULL`）
- `kind == REX_MEMORY_KIND_HEAP` → `detail.heap`：`base`/`size`/`alloc_stack[]`
- `kind == REX_MEMORY_KIND_VM` → `detail.vm`：`base`/`size`/`tag`（VM `user_tag`）/`alloc_stack[]`

### `RexStackLookupMask`

| 位 | 说明 |
|---|---|
| `REX_STACK_LOOKUP_REGION` | 线程栈区间与线程 ID |
| `REX_STACK_LOOKUP_FRAME` | 该地址所在栈帧的 `frame_pc` |
| `REX_STACK_LOOKUP_BACKTRACE` | 自该帧往上的调用链（最多 `REX_MEMORY_BACKTRACE_MAX = 40`） |
| `REX_STACK_LOOKUP_CROSS_THREAD` | 允许跨线程解帧 |
| `REX_STACK_LOOKUP_ROBUST_UNWIND` | **预留未实现，置位直接返 `false`** |

---

## 2. 监控开关、统计与防重入

```c
/* max_depth: 新分配抓几帧开辟栈（0=只记范围不抓栈）；首次调触发提前布防并搬入存量块 */
rbool rex_memory_heap_monitor_enable(ruint32 max_depth);
rbool rex_memory_vm_monitor_enable(ruint32 max_depth);

rbool rex_memory_heap_stats(REX_OUT RexHeapStats *output);
rbool rex_memory_vm_stats(REX_OUT RexVmStats *output);

/* 当前线程是否正处于堆监控内部重分配路径（防自定义 malloc hook 递归） */
rbool rex_memory_heap_is_reallocating(void);
```

---

## 3. 哨兵帧与覆盖边界（避坑必看）

- `REX_MEMORY_STACK_FRAME_PREENABLE`（`0xFFFFFFFF00000000ull`）：该块在监控启动前就已存在，开辟栈不可知。
- `REX_MEMORY_STACK_FRAME_OBFUSCATED`（`0xFFFFFFFF00000001ull`）：预留给抗混淆解帧的占位哨兵。
- **懒装语义**：未显式调 `*_monitor_enable` 时，首次 `lookup` 会自动布防（只记范围、不抓开辟栈）。若需**开辟栈**或尽早纳管存量块，请在入口提前调 `rex_memory_heap_monitor_enable(depth)` / `rex_memory_vm_monitor_enable(depth)`。
- **盲区**：
  - 堆：只覆盖经 `libmalloc` 各 zone 派发的分配；自带分配器（如 WebKit `bmalloc`）不在堆覆盖内（会落到 VM）。
  - VM：覆盖经 `libsystem` wrapper 的 `vm_allocate`/`mmap`；内联 `svc` 不可见。布防预种整张 VM map（含共享缓存），`live_bytes` 达数 GB 属正常现象非泄漏。
  - 栈：覆盖经 `libpthread` 创建的线程（`pthread_create`/GCD/`NSThread`/`std::thread`）；裸 mach 线程不覆盖。
