/*
 * Rex — 逆向底座库(纯 C)
 * rexsymbol.h —— 符号解析(多引擎)。对标 frida-gum gumsymbolutil:地址→符号(模块/符号名/偏移
 * /可选 file:line)、名字→地址、glob 模式匹配、加载外部符号文件。
 *
 * 两拨接口:
 *   便利 —— rex_symbol_from_address(addr, &out) 等:默认引擎、内部缓存,大多数场景直接用。
 *   自定义 —— 取对应引擎的符号器单例(无配置故单例、不用 free),对它点查/查名。单例持引擎状态、天然复用 ——
 *     尤其 system 引擎底层 CoreSymbolication 首次建符号化器较慢,全局建一次共享避免重建。
 *
 * 引擎多态(rex-c-style 对象模型:手写 vtable),每引擎一个单例、不用枚举:
 *   module —— 自研 symtab/export trie/OC 名索引;快、in-process、无 file/line。
 *   system —— 系统符号化器;给 file/line + 名字→地址 + glob;今由 gum/CoreSymbolication 撑,可后替换。
 * 便利层默认路由:地址→符号走 module(快),名字→地址 / glob 走 system。工厂不可用返 NULL。第三方藏在 backend。
 * 效率:地址→符号是点查(便宜,可逐帧调);名字→地址 / glob 是枚举(贵,扫全符号),按需用。
 * 名字→地址 / glob 只做简单匹配;结构化查询语言(exports:*!open$ 一类)另属 rex_api_resolver。
 */
#ifndef REX_SYMBOL_H
#define REX_SYMBOL_H

#include <IREX/rexdefs.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REX_MAX_PATH 260
#define REX_MAX_SYMBOL_NAME 2048

/* —— typedef 区域 —— */

typedef struct _RexSymbolizer RexSymbolizer;   /* 不透明符号器句柄(按引擎多态) */
typedef struct _RexSymbol RexSymbol;

/* 名字→地址枚举(同名多个 / glob 匹配)逐个交付:返 true 继续、false 提前停。 */
typedef rbool (*RexSymbolMatchFunc)(const rchar *name, RexAddress address, rpointer user_data);

/* —— 符号详情 —— */

/*
 * 一次地址→符号的结果。offset 是相对符号起始的字节偏移;file_name 为空串、line_number/column 为 0
 * 表示无源信息(仅 system 引擎在源信息可得时填)。名字为定长缓冲、随结构值传,无堆分配所有权。
 */
struct _RexSymbol
{
  RexAddress address;
  rsize offset;
  ruint32 line_number;
  ruint32 column;
  rchar module_name[REX_MAX_PATH + 1];
  rchar symbol_name[REX_MAX_SYMBOL_NAME + 1];
  rchar file_name[REX_MAX_PATH + 1];
};

/* —— 便利(免对象、默认引擎、内部缓存) —— */

REX_API rbool rex_symbol_from_address(RexAddress address, REX_OUT RexSymbol *output);
REX_API RexAddress rex_symbol_find(const rchar *name);   /* 首个;0 = 未找到 */
REX_API void rex_symbol_enumerate_named(const rchar *name, RexSymbolMatchFunc func, rpointer user_data);
REX_API void rex_symbol_enumerate_matching(const rchar *pattern, RexSymbolMatchFunc func, rpointer user_data);

REX_API rbool rex_symbol_load(const rchar *path);   /* 加载外部调试符号文件(.dSYM 等) */

/*
 * 把 symbol 渲染成可读串(module`symbol + 0xoffset (file:line)),写入调用方自备的 buffer
 * (截断到 buffer_size、末尾补 NUL,不分配、无需释放)。返回实际写入的字节数(不含结尾 NUL)。
 */
REX_API rsize rex_symbol_format(const RexSymbol *symbol, REX_OUT rchar *buffer, rsize buffer_size);

/* —— 自定义:符号器单例(每引擎一个;不归调用方 free;引擎不可用返 NULL) —— */

REX_API const RexSymbolizer *rex_symbolizer_obtain_module(void);
REX_API const RexSymbolizer *rex_symbolizer_obtain_system(void);

REX_API rbool rex_symbolizer_from_address(const RexSymbolizer *self, RexAddress address, REX_OUT RexSymbol *output);
REX_API RexAddress rex_symbolizer_find(const RexSymbolizer *self, const rchar *name);
REX_API void rex_symbolizer_enumerate_named(const RexSymbolizer *self, const rchar *name, RexSymbolMatchFunc func, rpointer user_data);
REX_API void rex_symbolizer_enumerate_matching(const RexSymbolizer *self, const rchar *pattern, RexSymbolMatchFunc func, rpointer user_data);

#ifdef __cplusplus
}
#endif

#endif // REX_SYMBOL_H
