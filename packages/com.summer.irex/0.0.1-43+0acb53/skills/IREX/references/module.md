# 运行时模块图与三维地址 Lookup（`rexmodule.h`）

`#include <IREX/rexmodule.h>` 提供格式中立的模块图、结构枚举与**一次性三维地址 lookup**（在哪：`模块→段→节`；是什么：`内容类型与命中项`；偏进去多少：`content_offset`）。

---

## 1. `RexModuleMap` 生命周期与刷新

| 接口 | 所有权 | 刷新方式 |
|---|---|---|
| `rex_module_map_obtain()` | **全局单例，严禁 free** | 随镜像加载/卸载自动无锁快照刷新 |
| `rex_module_map_new()` | 调用方 `rex_module_map_free` | 建图快照，手动调 `rex_module_map_update(map)` 同步 |
| `rex_module_map_new_filtered(func, user_data)` | 调用方 `rex_module_map_free` | 同上，`update` 时重跑过滤器 |

- **借用期**：从 `RexModuleMap` 取得的 `RexModule *` 归该 map 持有，**不要 free**；枚举回调收到的 `*Details` 指针仅在回调内有效。

---

## 2. 模块图查询与三维 Lookup

```c
ruint32    rex_module_map_get_count(RexModuleMap *self);
RexModule *rex_module_map_get(RexModuleMap *self, ruint32 index);
RexModule *rex_module_map_find(RexModuleMap *self, const rchar *name);
RexModule *rex_module_map_find_by_address(RexModuleMap *self, RexAddress address);
RexModule *rex_module_map_find_main(RexModuleMap *self);
void       rex_module_map_enumerate(RexModuleMap *self, RexFoundModuleFunc func, rpointer user_data);

/* 核心三维查询：按 mask 按需解维 */
rbool rex_module_map_lookup(RexModuleMap *self, RexAddress address,
    RexModuleLookupMask mask, REX_OUT RexModuleLookup *output);

/* 轻量特例：只要函数边界，不解名字 */
rbool rex_module_map_find_function_range(RexModuleMap *self, RexAddress address,
    REX_OUT RexMemoryRange *output);

/* 跨全图搜导出符号；未命中返 0 */
RexAddress rex_module_map_find_export_by_name(RexModuleMap *self, const rchar *name);
```

### `RexModuleLookupMask`（位正交，按需付开销）

| 位 | 说明 |
|---|---|
| `REX_MODULE_LOOKUP_LOCATE` | 定位 `scope`/`module`/`segment_name`/`section_name`（两次 bsearch，恒安全） |
| `REX_MODULE_LOOKUP_KIND` | 判 `kind`（`FUNCTION`/`STUB`/`INDIRECT`/`OBJC_STUB`/`DATA`/`HEADER`/`METADATA`/`LINKEDIT` 等） |
| `REX_MODULE_LOOKUP_NAME` | 解函数名（含 ObjC `"-[Class sel]"`）与精确函数范围（懒建名池） |
| `REX_MODULE_LOOKUP_SYMBOL` | 解 `STUB`/`INDIRECT`/`OBJC_STUB` 的 `detail.stub` / `detail.indirect` |
| `REX_MODULE_LOOKUP_STRUCT` | 解 `HEADER`/`METADATA`/`LINKEDIT`/`DATA` 的 `detail.structure`（如 `CSTRING`/`CFSTRING`/`OBJC_CLASS`/`OBJC_IVAR`/`LOAD_COMMAND` 等） |
| `REX_MODULE_LOOKUP_FULL` | 组合宏 = `LOCATE | KIND | NAME | SYMBOL`（不含 `STRUCT`，热路径不为结构解析付费；要数据详情请用 `REX_MODULE_LOOKUP_FULL | REX_MODULE_LOOKUP_STRUCT`） |

**注意点**：从 `FULL` 排除某维用 `& ~X`，**不要用 `^ X`**。

---

## 3. 单模块属性与结构枚举

- 属性：`rex_module_get_name`、`rex_module_get_version`、`rex_module_get_path`、`rex_module_get_slide`、`rex_module_get_flags`（`MAIN`/`SYSTEM`/`SHARED_CACHE`/`ENCRYPTED`）
- 枚举：`rex_module_enumerate_segments` / `sections` / `symbols`（全符号表含私有/本地） / `imports` / `exports`（仅导出 trie） / `dependencies` / `bindings` / `ranges(mod, prot, cb, ud)`
- 范围与按名查：
  - `rex_module_find_range(mod, segment, section, &out)`（`section == NULL` 取整段）
  - `rex_module_find_symbol_by_name(mod, name)`（全符号表含私有/内部）
  - `rex_module_find_export_by_name(mod, name)`（仅公开导出）

---

## 4. 最小示例

```c
RexModuleMap *map = rex_module_map_obtain();
RexModuleLookup lk = { 0 };
if (rex_module_map_lookup(map, pc, REX_MODULE_LOOKUP_FULL, &lk)) {
  if (lk.kind == REX_MODULE_CONTENT_FUNCTION) {
    printf("%s!%s + 0x%zx\n",
        rex_module_get_name(lk.module),
        lk.detail.function.name ? lk.detail.function.name : "<stripped>",
        lk.content_offset);
  }
}
```
