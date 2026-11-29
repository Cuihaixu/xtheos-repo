/*
 * Rex — 运行时模块解析(rex_module):格式中立的模块图 · 发现 · 结构枚举 · 三维地址 lookup。
 *
 * 能力底线是 frida-gum 模块四族(GumModule / GumModuleMap / gum_process_* / GumModuleRegistry)
 * 的全集,在其上叠 gum 没有的一次性三维回答:「在哪(模块→段→节)· 是什么(内容类型与命中项)·
 * 偏进去多少」。
 *
 * 格式中立:本头只表达两端(Mach-O / ELF)皆有的概念。格式专属的深度解析(load command 字段、
 * __LINKEDIT 细分、共享缓存、ObjC 方法表)见 <rex/rexmacho.h>;少数只在单一格式产生的取值,
 * 在同一枚举内划出格式专属区,不强行统一。
 *
 * 符号双轨:symbols 覆盖全符号表(含私有 N_PEXT 与本地 local —— 逆向要的内部函数在此),
 * exports 仅导出 trie 的公开符号。被 strip 的二进制丢失 local 符号名(只余 function_starts
 * 边界);共享缓存内系统 dylib 的 local 符号在独立文件、设备上常缺 —— 这两种按「名称不可知
 * (name == NULL)+ 仍给边界」处理,非缺陷。
 *
 * 借用期:RexModule * 由所属 RexModuleMap 持有,调用方不得 free —— 实例图在该图存活且未
 * update 期间有效,全局图见下方生命周期块;枚举回调收到的 details 仅在回调内有效,要留存
 * 自行拷贝。
 */
#ifndef REX_MODULE_H
#define REX_MODULE_H

#include <IREX/rexdefs.h>

/* STRUCT 详情按格式门控:命中项系统结构给原生指针(不封),私有结构 rex 封装(见 RexStructInfo)。
 * 每个 build 只见本格式成员;中立部分(kind/segment/section…)恒在门外。ELF 将来同位 #elif 补。 */
#if REX_OS_DARWIN
# include <mach-o/loader.h>     /* 系统结构:mach_header_64 / load_command / section_64 */
# include <mach-o/nlist.h>      /* 系统结构:nlist_64 */
# include <IREX/rexmacho.h>      /* 私有封装:RexMachoObjcClass / RexMachoObjcIvar / RexMachoLinkeditRegion */
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef ruint32 RexModuleFlags;

typedef struct _RexModule RexModule;
typedef struct _RexModuleMap RexModuleMap;

typedef struct _RexRangeDetails RexRangeDetails;
typedef struct _RexSegmentDetails RexSegmentDetails;
typedef struct _RexSectionDetails RexSectionDetails;
typedef struct _RexSymbolSection RexSymbolSection;
typedef struct _RexSymbolDetails RexSymbolDetails;
typedef struct _RexImportDetails RexImportDetails;
typedef struct _RexExportDetails RexExportDetails;
typedef struct _RexDependencyDetails RexDependencyDetails;
typedef struct _RexBindingDetails RexBindingDetails;
typedef struct _RexFunctionInfo RexFunctionInfo;
typedef struct _RexStubInfo RexStubInfo;
typedef struct _RexIndirectInfo RexIndirectInfo;
typedef struct _RexStructInfo RexStructInfo;
typedef struct _RexModuleLookup RexModuleLookup;

typedef rbool (*RexModuleFilterFunc)(RexModule *module, rpointer user_data);
typedef rbool (*RexFoundModuleFunc)(RexModule *module, rpointer user_data);
typedef rbool (*RexFoundRangeFunc)(const RexRangeDetails *details, rpointer user_data);
typedef rbool (*RexFoundSegmentFunc)(const RexSegmentDetails *details, rpointer user_data);
typedef rbool (*RexFoundSectionFunc)(const RexSectionDetails *details, rpointer user_data);
typedef rbool (*RexFoundSymbolFunc)(const RexSymbolDetails *details, rpointer user_data);
typedef rbool (*RexFoundImportFunc)(const RexImportDetails *details, rpointer user_data);
typedef rbool (*RexFoundExportFunc)(const RexExportDetails *details, rpointer user_data);
typedef rbool (*RexFoundDependencyFunc)(const RexDependencyDetails *details, rpointer user_data);
typedef rbool (*RexFoundBindingFunc)(const RexBindingDetails *details, rpointer user_data);

/* SYSTEM 按路径前缀判(/usr/lib、/System、/Library),与 SHARED_CACHE 正交 —— 缓存外也有系统库。 */
enum _RexModuleFlags {
  REX_MODULE_NONE         = 0,
  REX_MODULE_MAIN         = 1 << 0,
  REX_MODULE_SYSTEM       = 1 << 1,
  REX_MODULE_SHARED_CACHE = 1 << 2,
  REX_MODULE_ENCRYPTED    = 1 << 3,
};

/* SHARED_CACHE = 在共享缓存内但不属任何单模块段(如合并 __LINKEDIT)。 */
typedef enum {
  REX_MODULE_SCOPE_NONE = 0,
  REX_MODULE_SCOPE_SHARED_CACHE,
  REX_MODULE_SCOPE_MODULE,
} RexModuleScope;

/*
 * lookup 要解哪几维。位正交,未置的不计算 —— 省开销,也能绕开会崩 / 未实现的维。
 * content / content_offset 始终填到已解的最深一层:仅 LOCATE/KIND 时为命中节范围与偏进节;
 * 解了 NAME/SYMBOL 时细化到命中项(函数 / 桩 / 间接槽)范围与偏进项。
 *
 * 白名单(只要几维)直接置位;黑名单(全要但排掉几维)从全集 AND-NOT:
 *   mask = REX_MODULE_LOOKUP_FULL & ~REX_MODULE_LOOKUP_NAME;   // 全量但不建名池(避开 OC 名等会崩的解析)
 * 用 `& ~X` 清除,勿用 `^ X`(异或在 X 不在集合内时会反向加上)。
 */
typedef ruint32 RexModuleLookupMask;

enum {
  REX_MODULE_LOOKUP_LOCATE = 1 << 0,  /* 定位:scope/module/segment_name/section_name(两次 bsearch,恒安全) */
  REX_MODULE_LOOKUP_KIND   = 1 << 1,  /* 内容类型:kind(按节名/区域派,不解 detail、不建名池) */
  REX_MODULE_LOOKUP_NAME   = 1 << 2,  /* FUNCTION 名 + 函数范围(触发名池懒建;OC 方法名在此) */
  REX_MODULE_LOOKUP_SYMBOL = 1 << 3,  /* STUB/INDIRECT/OBJC_STUB 的 detail(符号/目标/selector) */
  REX_MODULE_LOOKUP_STRUCT = 1 << 4,  /* 结构化维:HEADER/METADATA/LINKEDIT/DATA 命中填 detail.structure(四族);未置则同 012 */
};

/* 便利:FULL = 代码项全量(不含 STRUCT)。黑名单从此 AND-NOT;STRUCT 为数据项族,按需叠加 (FULL | STRUCT),
 * 不折进 FULL —— 热路径(符号化)不为结构解析付费。 */
#define REX_MODULE_LOOKUP_FULL \
  (REX_MODULE_LOOKUP_LOCATE | REX_MODULE_LOOKUP_KIND | REX_MODULE_LOOKUP_NAME | REX_MODULE_LOOKUP_SYMBOL)

typedef enum {
  /* Common */
  REX_MODULE_CONTENT_NONE = 0,
  REX_MODULE_CONTENT_HEADER,
  REX_MODULE_CONTENT_METADATA,    /* load commands / program headers;字段级见 rexmacho.h */
  REX_MODULE_CONTENT_FUNCTION,
  REX_MODULE_CONTENT_STUB,        /* __stubs / PLT */
  REX_MODULE_CONTENT_INDIRECT,    /* __got / GOT */
  REX_MODULE_CONTENT_INIT_FUNC,   /* __mod_init_func / .init_array */
  REX_MODULE_CONTENT_LINKEDIT,    /* 符号表 / 字符串表 / trie 等元数据区;子区细分见 rexmacho.h */
  REX_MODULE_CONTENT_DATA,
  /* Mach-O */
  REX_MODULE_CONTENT_OBJC_STUB,   /* 用 detail.stub,symbol 装 selector */
} RexModuleContentKind;

/* STRUCT 命中项类型:决定 RexStructInfo.as 取哪个成员。四族(加载指令/LINKEDIT/数据)统一于此。 */
typedef enum {
  REX_STRUCT_NONE = 0,
  /* 加载指令族 */
  REX_STRUCT_HEADER,              /* Mach header → as.header */
  REX_STRUCT_LOAD_COMMAND,        /* load command → as.command(按 cmd 再 cast 具体 LC) */
  /* LINKEDIT 族 */
  REX_STRUCT_SYMBOL,              /* 符号表条目 → as.symbol(nlist_64) */
  REX_STRUCT_LINKEDIT,            /* 其它子区(rebase/bind/trie/func_starts…)→ as.linkedit */
  /* 数据族 */
  REX_STRUCT_OBJC_CLASS,          /* OC 类 → as.oc_class(私有封) */
  REX_STRUCT_OBJC_IVAR,           /* OC ivar → as.oc_ivar(私有封) */
  REX_STRUCT_OBJC_REF,            /* OC 引用槽 → as.name(目标名;引用类别看 section_name) */
  REX_STRUCT_CSTRING,             /* C 字符串 → as.text */
  REX_STRUCT_CFSTRING,            /* __cfstring → as.text(utf8) */
} RexStructKind;

/* 逆向命门:私有 / 本地即「内部函数」。 */
typedef enum {
  REX_SYMBOL_BINDING_LOCAL = 0,
  REX_SYMBOL_BINDING_PRIVATE_EXTERNAL,
  REX_SYMBOL_BINDING_GLOBAL,
} RexSymbolBinding;

typedef enum {
  /* Common */
  REX_SYMBOL_UNKNOWN = 0,
  REX_SYMBOL_SECTION,
  REX_SYMBOL_UNDEFINED,
  /* Mach-O */
  REX_SYMBOL_ABSOLUTE,
  REX_SYMBOL_INDIRECT,
  /* ELF */
  REX_SYMBOL_OBJECT,
  REX_SYMBOL_FUNCTION,
  REX_SYMBOL_FILE,
  REX_SYMBOL_COMMON,
  REX_SYMBOL_TLS,
} RexSymbolKind;

typedef enum {
  REX_IMPORT_UNKNOWN = 0,
  REX_IMPORT_FUNCTION,
  REX_IMPORT_VARIABLE,
} RexImportType;

typedef enum {
  REX_EXPORT_FUNCTION = 0,
  REX_EXPORT_VARIABLE,
  REX_EXPORT_REEXPORT,
} RexExportType;

typedef enum {
  REX_DEPENDENCY_REGULAR = 0,
  REX_DEPENDENCY_WEAK,
  REX_DEPENDENCY_REEXPORT,
  REX_DEPENDENCY_UPWARD,
} RexDependencyType;

struct _RexRangeDetails
{
  RexMemoryRange range;
  RexPageProtection protection;
  const rchar *segment_name;
};

struct _RexSegmentDetails
{
  const rchar *name;
  RexMemoryRange range;
  ruint64 file_offset;
  ruint64 file_size;
  RexPageProtection protection;
};

/* id 是限定名(Mach-O 为 "__TEXT.__text",ELF 即节名),name 是短名。 */
struct _RexSectionDetails
{
  const rchar *id;
  const rchar *name;
  RexMemoryRange range;
  ruint64 file_offset;
  RexPageProtection protection;
};

struct _RexSymbolSection
{
  const rchar *id;
  RexPageProtection protection;
};

/*
 * name == NULL = 名称不可知(strip / 共享缓存 local 缺失),此时靠 address + size 定位。
 * size 由 function_starts 或下一个符号推出(符号表本身不记大小),推不出为 0。
 * section 为 NULL 表示未定义符号(导入)。
 */
struct _RexSymbolDetails
{
  const rchar *name;
  RexAddress address;
  rsize size;
  RexSymbolKind kind;
  RexSymbolBinding binding;
  const RexSymbolSection *section;
};

/* module = 来源库名(可为 NULL);address 为已解析目标,未解析为 0;slot = 间接指针槽址。 */
struct _RexImportDetails
{
  const rchar *name;
  const rchar *module;
  RexAddress address;
  RexAddress slot;
  RexImportType type;
};

struct _RexExportDetails
{
  const rchar *name;
  RexAddress address;
  rsize size;
  RexExportType type;
};

struct _RexDependencyDetails
{
  const rchar *name;
  RexDependencyType type;
};

/* slot 是槽自身地址,target 是其当前指向。 */
struct _RexBindingDetails
{
  const rchar *symbol;
  RexAddress slot;
  RexAddress target;
};

/*
 * ObjC 方法在此以 "-[Class sel]" / "+[Class sel]" 形式出现 —— 名字就是名字,本层不区分它
 * 来自符号表还是方法表。语义为「编译期归属」:回答"这段代码编译时是哪个函数/方法",非
 * "此刻 selector 派发到哪" —— 故 swizzle 后仍返回编译期方法名(既定行为),运行时动态构造
 * 的方法则 name 为 NULL。
 */
struct _RexFunctionInfo
{
  const rchar *name;
};

struct _RexStubInfo
{
  const rchar *symbol;
  RexAddress slot;
};

struct _RexIndirectInfo
{
  const rchar *symbol;
  RexAddress target;
};

/*
 * STRUCT 命中详情,按 sub_kind 取 as:
 *   **系统结构 → 原生指针**(header/command/symbol,借用镜像 / accessor 内存,存活期内有效);
 *   **私有结构 → 值封装**(oc_class/oc_ivar,rex 已解析好的值;内含 name 指针借用镜像);
 *   字符串 → 借用指针(text/name)。
 * item/size 是命中项坐标;跨格式成员由 REX_OS_* 门控(ELF 同位 #elif 补)。
 */
struct _RexStructInfo
{
  RexStructKind sub_kind;
  RexAddress item;                /* 命中项基址(preferred/VM,按态) */
  rsize size;                     /* 命中项字节数 */
#if REX_OS_DARWIN
  union
  {
    const struct mach_header_64 *header;    /* 系统:原生指针 */
    const struct load_command   *command;   /* 系统:原生指针(按 cmd cast 具体 LC) */
    const struct nlist_64       *symbol;    /* 系统:原生指针 */
    RexMachoObjcClass            oc_class;   /* 私有:值封装 */
    RexMachoObjcIvar             oc_ivar;    /* 私有:值封装 */
    const rchar                 *text;       /* CSTRING / CFSTRING 串本体 */
    const rchar                 *name;       /* OBJC_REF 目标名 / LINKEDIT 子表名 */
  } as;
#endif
};

/*
 * 一次 lookup 的三维结果:
 *   定位 —— scope + module + segment_name + section_name(未命中该层时为 NULL)
 *   内容 —— kind + detail(按 kind 取:FUNCTION→function,STUB/OBJC_STUB→stub,INDIRECT→indirect)
 *   偏移 —— content 是命中项的范围,content_offset = address - content.base
 *
 * STRUCT 掩码(结构化维):置位时 HEADER / METADATA / LINKEDIT / DATA 命中额外填 detail.structure
 * (按 RexStructInfo.sub_kind 取 as 成员;未解出为 sub_kind==NONE)。不置则这些 kind 无 detail、行为同 012。
 */
struct _RexModuleLookup
{
  RexAddress address;
  RexModuleScope scope;

  RexModule *module;
  const rchar *segment_name;
  const rchar *section_name;

  RexModuleContentKind kind;
  RexMemoryRange content;
  rsize content_offset;
  union
  {
    RexFunctionInfo function;
    RexStubInfo stub;
    RexIndirectInfo indirect;
    RexStructInfo structure;
  } detail;
};

/*
 * 模块图生命周期。new / new_filtered 得到的实例由调用方 free;obtain 返回的全局默认图不归
 * 调用方 free。
 *
 * 刷新分两档:全局默认图随模块加载 / 卸载自动刷新,调用方无需感知;new / new_filtered 的实例
 * 是建图那刻的快照,靠 update 手动同步 —— 失效时刻由调用方自己定,带过滤器者在此重跑过滤器。
 *
 * 刷新走快照 + 原子换指针,读端无锁:进行中的查询恒看到完整的旧快照或完整的新快照,故不设
 * lock / unlock。全局图卸载模块时条目只摘出索引、不立即释放,故已取得的 RexModule * 至多过期
 * (查得到旧值),不会悬空。
 */
REX_API RexModuleMap *rex_module_map_new(void);
REX_API RexModuleMap *rex_module_map_new_filtered(RexModuleFilterFunc func, rpointer user_data);
REX_API void rex_module_map_free(RexModuleMap *self);
REX_API RexModuleMap *rex_module_map_obtain(void);
REX_API void rex_module_map_update(RexModuleMap *self);

REX_API ruint32 rex_module_map_get_count(RexModuleMap *self);
REX_API RexModule *rex_module_map_get(RexModuleMap *self, ruint32 index);
REX_API RexModule *rex_module_map_find(RexModuleMap *self, const rchar *name);
REX_API RexModule *rex_module_map_find_by_address(RexModuleMap *self, RexAddress address);
REX_API RexModule *rex_module_map_find_main(RexModuleMap *self);
REX_API void rex_module_map_enumerate(RexModuleMap *self, RexFoundModuleFunc func, rpointer user_data);

/* 地址落在本图收录的任一模块内返 true(按 mask 填 output,未置的维留零/NONE);否则返 false,output 不被写。 */
REX_API rbool rex_module_map_lookup(RexModuleMap *self, RexAddress address, RexModuleLookupMask mask, REX_OUT RexModuleLookup *output);

/* lookup 的轻量特例:只要函数边界,不解名字也不判内容类型。 */
REX_API rbool rex_module_map_find_function_range(RexModuleMap *self, RexAddress address, REX_OUT RexMemoryRange *output);

/* 跨全图搜导出符号(不指定模块);未命中返 0。 */
REX_API RexAddress rex_module_map_find_export_by_name(RexModuleMap *self, const rchar *name);

REX_API const rchar *rex_module_get_name(RexModule *self);
REX_API const rchar *rex_module_get_version(RexModule *self);
REX_API const rchar *rex_module_get_path(RexModule *self);
REX_API ruintptr rex_module_get_slide(RexModule *self);
REX_API RexModuleFlags rex_module_get_flags(RexModule *self);

REX_API void rex_module_enumerate_segments(RexModule *self, RexFoundSegmentFunc func, rpointer user_data);
REX_API void rex_module_enumerate_sections(RexModule *self, RexFoundSectionFunc func, rpointer user_data);
REX_API void rex_module_enumerate_symbols(RexModule *self, RexFoundSymbolFunc func, rpointer user_data);
REX_API void rex_module_enumerate_imports(RexModule *self, RexFoundImportFunc func, rpointer user_data);
REX_API void rex_module_enumerate_exports(RexModule *self, RexFoundExportFunc func, rpointer user_data);
REX_API void rex_module_enumerate_dependencies(RexModule *self, RexFoundDependencyFunc func, rpointer user_data);
REX_API void rex_module_enumerate_bindings(RexModule *self, RexFoundBindingFunc func, rpointer user_data);

/* 只枚举页保护与 prot 相符的区间(如取本模块全部可执行区)。 */
REX_API void rex_module_enumerate_ranges(RexModule *self, RexPageProtection prot, RexFoundRangeFunc func, rpointer user_data);

/* 段名 + 节名取范围;section 传 NULL = 取整个段范围。 */
REX_API rbool rex_module_find_range(RexModule *self, const rchar *segment, const rchar *section, REX_OUT RexMemoryRange *output);

/* symbol 搜全符号表(含私有 / 内部);export 仅搜导出 trie(公开)。未命中返 0。 */
REX_API RexAddress rex_module_find_symbol_by_name(RexModule *self, const rchar *name);
REX_API RexAddress rex_module_find_export_by_name(RexModule *self, const rchar *name);

#ifdef __cplusplus
}
#endif

#endif /* REX_MODULE_H */
