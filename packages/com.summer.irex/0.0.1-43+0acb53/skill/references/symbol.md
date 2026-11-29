# 多引擎符号解析（`rexsymbol.h`）

`#include <IREX/rexsymbol.h>` 提供地址→符号、名字→地址、glob 模式匹配与外部 `.dSYM` 加载，内置 `module`（自研快路径）和 `system`（CoreSymbolication）双引擎。

---

## 1. 便利接口（自动路由最优引擎）

| 函数 | 默认引擎 | 说明 |
|---|---|---|
| `rex_symbol_from_address(addr, &out)` | `module`（快） | 点查地址对应模块、符号名与偏移（便宜，可逐帧调用） |
| `rex_symbol_find(name)` | `system` | 查首个匹配地址，未找到返 `0`（全符号扫描，较贵） |
| `rex_symbol_enumerate_named(name, cb, ud)` | `system` | 枚举全部同名符号（回调返 `false` 提前停） |
| `rex_symbol_enumerate_matching(pattern, cb, ud)` | `system` | glob 模糊匹配（如 `"*objc_msgSend*"`） |
| `rex_symbol_load(path)` | `system` | 加载外部调试符号文件（如 `.dSYM`） |
| `rex_symbol_format(&sym, buf, buf_size)` | 通用 | 格式化为 ``module`symbol + 0xoffset (file:line)``，不堆分配，返实际写入字节数 |

---

## 2. 自定义引擎单例（严禁 free）

```c
const RexSymbolizer *rex_symbolizer_obtain_module(void); /* 自研 symtab/export/OC 索引；快、无 file:line */
const RexSymbolizer *rex_symbolizer_obtain_system(void); /* CoreSymbolication；含 file:line、支持 name/glob */

rbool      rex_symbolizer_from_address(const RexSymbolizer *self, RexAddress address, REX_OUT RexSymbol *output);
RexAddress rex_symbolizer_find(const RexSymbolizer *self, const rchar *name);
void       rex_symbolizer_enumerate_named(const RexSymbolizer *self, const rchar *name, RexSymbolMatchFunc func, rpointer user_data);
void       rex_symbolizer_enumerate_matching(const RexSymbolizer *self, const rchar *pattern, RexSymbolMatchFunc func, rpointer user_data);
```

### `RexSymbol` 结构（值容器，无堆所有权）

- `address`、`offset`（相对符号起始偏移）
- `line_number`、`column`（仅 `system` 引擎且有源信息时非 0）
- `module_name[REX_MAX_PATH + 1]`（261）、`symbol_name[REX_MAX_SYMBOL_NAME + 1]`（2049）、`file_name[REX_MAX_PATH + 1]`（261）

**注意点**：`RexSymbol` 体积约 2.6KB，尽量不要在极深递归栈帧里大量分配。
