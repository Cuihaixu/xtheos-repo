/*
 * Rex — Mach-O 格式解析(rex_macho)公开 C API:darwin 专属的格式层地基。
 *
 * 是 rex_module(中立层)与未来 rex_inject(无痕注入)的共同地基,可独立使用。
 * 依赖单向:rex_module / rex_inject → rex_macho,反向禁止。
 * 职责:**纯解析,零缓存**;句柄只持解析上下文,缓存由消费方负责。只做**读**(写侧另立 rex_macho_writer)。
 *
 * ── 三个维度,各归其位 ──
 *   ① 结构元数据      → RexMacho 基类:段/节/符号/依赖/loadcmd/OC 的**名字/偏移/大小/属性**,
 *                       不碰实际字节,与形态、寻址无关。
 *   ② 取字节 / 按地址 → RexMachoAccessor 访问器:read / section_content / translate / 各类 lookup。
 *                       访问器 = 地址空间 + 取字节方式,把"VM 寻址 vs 文件寻址"收编成一个概念。
 *   ③ 形态独有        → RexMachoImage(slide / 共享缓存)· RexMachoFile(fat);经带检测的向下转换取得。
 *
 *   划分判据:**只要元数据 → 基类;要真取字节、或按地址定位 → 访问器。**
 *   (如 find_section 给"节在哪多大"= 基类;section_content 给"字节"= 访问器。)
 *
 * ── 形态与寻址的关系 ──
 *   内存态:仅 VM 访问器(运行时地址)。
 *   文件态:VM 访问器(preferred vmaddr)+ 文件访问器(file offset),二者可 translate 互转
 *           (可能失败:zerofill / __PAGEZERO 在文件中不存在;非映射区无 VM 地址)。
 *   未来跨进程解析只是**再加一个访问器**,上层接口不变。
 *
 * ── 时机(内存态)──
 *   跟指针(ObjC/绑定)需镜像**已 fixup**。天然满足:dyld 加载序 mmap→fixup→通知→(+load/初始化),
 *   故凡可枚举/回调到的镜像均已 fixup;+load 起步 + 查询时解析安全。
 *   唯一纪律:**不在 add_image 回调内深解析**(持加载器锁),延后到查询。
 *   ObjC 为静态自读方法表,只需指针已 fixup,不需 objc runtime realize。
 *
 * ── ObjC 语义 ── 编译期归属:方法表 IMP→__text 编译期焊死,swizzle 后仍返编译期名;
 *   运行时动态构造的方法报"不可知"。枚举回调统一用 block(只服务 Apple)。
 */
#ifndef REX_MACHO_H
#define REX_MACHO_H

#include <IREX/rexdefs.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════════════════════ 句柄 ═══════════════════════ */

typedef struct _RexMacho RexMacho;                  /* 基类:结构解析 */
typedef struct _RexMachoImage RexMachoImage;        /* 内存态(is-a RexMacho) */
typedef struct _RexMachoFile RexMachoFile;          /* 文件态(is-a RexMacho),rex_inject 留位 */
typedef struct _RexMachoAccessor RexMachoAccessor;  /* 访问器:地址空间 + 取字节 */

/* 对象判别式(值与派生类型名对齐:IMAGE→to_image,FILE→to_file)。 */
typedef enum {
  REX_MACHO_KIND_IMAGE = 0,   /* 已加载镜像:运行时寻址,指针已 fixup */
  REX_MACHO_KIND_FILE,        /* 磁盘文件 / blob:VM(preferred)+ 文件双寻址,指针未 fixup */
} RexMachoKind;

/* ═══════════════════════ 值类型 ═══════════════════════ */

/* 借用视图:指向镜像内存/文件缓冲的一段字节;bytes==NULL = 不存在。 */
typedef struct _RexMachoBytes RexMachoBytes;

typedef struct _RexMachoSegment RexMachoSegment;
typedef struct _RexMachoSection RexMachoSection;
typedef struct _RexMachoSymbol RexMachoSymbol;
typedef struct _RexMachoDylib RexMachoDylib;
typedef struct _RexMachoCommand RexMachoCommand;
typedef struct _RexMachoObjcClass RexMachoObjcClass;
typedef struct _RexMachoObjcMethod RexMachoObjcMethod;
typedef struct _RexMachoObjcIvar RexMachoObjcIvar;
typedef struct _RexMachoArch RexMachoArch;
typedef struct _RexMachoFixup RexMachoFixup;
typedef struct _RexMachoIndirectSymbol RexMachoIndirectSymbol;

/* 地址 lookup 的定位结果 */
typedef struct _RexMachoCommandField RexMachoCommandField;
typedef struct _RexMachoLinkeditRegion RexMachoLinkeditRegion;

struct _RexMachoBytes
{
  rconstpointer bytes;
  rsize size;
};

/*
 * 段:vmaddr / file_offset 均为 load command **原始值**(preferred,未加 slide)。
 * 运行时段范围 = vmaddr + slide(见 rex_macho_image_get_slide)。
 */
struct _RexMachoSegment
{
  const rchar *name;
  RexAddress vmaddr;         /* preferred(未 slide) */
  rsize vmsize;
  ruint64 file_offset;
  ruint64 file_size;         /* < vmsize 表示有 zerofill 尾部 */
  ruint32 flags;
  ruint16 index;
  RexPageProtection max_prot;
  RexPageProtection init_prot;
};

/* 节:address 亦为 preferred(未 slide)。 */
struct _RexMachoSection
{
  const rchar *name;
  const rchar *segment_name;
  ruint32 seg_index;
  ruint32 flags;             /* S_* section type + attributes */
  ruint32 alignment;
  RexAddress address;        /* preferred(未 slide) */
  rsize size;
  ruint64 file_offset;
  ruint32 reserved1;
  ruint32 reserved2;
};

/* 符号(nlist)。type/sect/desc 1:1 映射 nlist_64;address 为 preferred。 */
struct _RexMachoSymbol
{
  const rchar *name;
  RexAddress address;
  ruint8 type;
  ruint8 sect;
  ruint16 desc;
  rbool is_defined;
  rbool is_exported;
};

struct _RexMachoDylib
{
  const rchar *path;
  ruint32 ordinal;
  rbool weak;
  rbool reexport;
  rbool upward;
};

struct _RexMachoCommand
{
  ruint32 type;              /* LC_* */
  const rchar *type_name;    /* "LC_SEGMENT_64" */
  RexMemoryRange range;      /* 命令自身范围(按所属访问器的地址空间) */
};

struct _RexMachoObjcClass
{
  const rchar *name;
  RexAddress isa;
  RexAddress superclass;
  rbool is_swift;
  rbool is_meta;
};

/* selector==NULL = 名称不可知(运行时动态构造)。 */
struct _RexMachoObjcMethod
{
  const rchar *class_name;
  const rchar *selector;
  rbool is_class_method;
  RexMemoryRange imp;
};

/* OC 实例变量(私有 ivar_t;name/type 可为 NULL)。offset = ivar 相对实例基址的字节偏移。 */
struct _RexMachoObjcIvar
{
  const rchar *class_name;
  const rchar *name;
  const rchar *type;         /* @encode 类型串 */
  ruint32 offset;
};

/* fat 里一个 slice = 一个架构。 */
struct _RexMachoArch
{
  ruint32 cpu_type;
  ruint32 cpu_subtype;
  const rchar *name;         /* "arm64" / "arm64e" / "x86_64" */
};

/* 统一 fixup(rebase/bind 归一,对齐 dyld mach_o::Fixup),供 rex_inject 手动映射时应用。 */
typedef enum {
  REX_MACHO_FIXUP_REBASE = 0,
  REX_MACHO_FIXUP_BIND,
} RexMachoFixupKind;

struct _RexMachoFixup
{
  RexMachoFixupKind kind;
  ruint32 segment_index;
  ruint64 segment_offset;    /* 修复位置:段内偏移 */
  rbool authenticated;       /* arm64e 认证指针 */
  /* bind 用 */
  const rchar *symbol;
  rint32 lib_ordinal;
  rint64 addend;
  rbool weak_import;
  /* rebase 用 */
  ruint64 target_vmoffset;
};

/*
 * 间接指针槽:__got / __auth_got / __stubs / __auth_stubs / __la_symbol_ptr 里的一条。
 * 走 LC_DYSYMTAB 间接符号表 + 节 reserved1(表内起点)/reserved2(stub 步长),不依赖 fixup 链
 * —— 故内存态亦可读(区别于 enumerate_fixups)。name 来自 nlist;library_ordinal 为来源库序号
 * (经 rex_macho_get_dependency_path 解库名;SELF/FLAT/WEAK 用负值特例)。target 是槽当前指向:
 * 内存态为已 fixup 的目标,文件态 / 未解析为 0。is_stub:true=桩(可执行跳板),false=指针槽。
 */
struct _RexMachoIndirectSymbol
{
  const rchar *name;
  const rchar *section_name;
  RexAddress slot;
  RexAddress target;
  rint32 library_ordinal;
  rbool is_stub;
};

/* __LINKEDIT 子区(该段无 section,按各表切分)。 */
typedef enum {
  REX_MACHO_LINKEDIT_UNKNOWN = 0,
  REX_MACHO_LINKEDIT_REBASE,
  REX_MACHO_LINKEDIT_BIND,
  REX_MACHO_LINKEDIT_WEAK_BIND,
  REX_MACHO_LINKEDIT_LAZY_BIND,
  REX_MACHO_LINKEDIT_EXPORT_TRIE,
  REX_MACHO_LINKEDIT_CHAINED_FIXUPS,
  REX_MACHO_LINKEDIT_FUNCTION_STARTS,
  REX_MACHO_LINKEDIT_DATA_IN_CODE,
  REX_MACHO_LINKEDIT_SYMBOL_TABLE,
  REX_MACHO_LINKEDIT_STRING_TABLE,
  REX_MACHO_LINKEDIT_INDIRECT_SYMBOL_TABLE,
  REX_MACHO_LINKEDIT_CODE_SIGNATURE,
} RexMachoLinkeditKind;

struct _RexMachoLinkeditRegion
{
  RexMachoLinkeditKind kind;
  const rchar *name;
  RexMemoryRange range;
  rsize offset;              /* 查询地址在该区内的偏移 */
};

/* 落在某条 load command 的哪个字段;field_name==NULL = 命令内非已知字段。 */
struct _RexMachoCommandField
{
  ruint32 command_type;
  const rchar *command_name;
  RexMemoryRange command;
  const rchar *field_name;
  RexMemoryRange field;
  rsize field_offset;
};

/* ═══════════════════════ 枚举回调(block) ═══════════════════════ */

#if REX_OS_DARWIN && defined(__BLOCKS__) && !defined(REX_NO_BLOCKS)
typedef void (^RexMachoSegmentBlock)(const RexMachoSegment *segment, rbool *stop);
typedef void (^RexMachoSectionBlock)(const RexMachoSection *section, rbool *stop);
typedef void (^RexMachoCommandBlock)(const RexMachoCommand *command, rbool *stop);
typedef void (^RexMachoDylibBlock)(const RexMachoDylib *dylib, rbool *stop);
typedef void (^RexMachoSymbolBlock)(const RexMachoSymbol *symbol, rbool *stop);
typedef void (^RexMachoFunctionStartBlock)(ruint64 vmoffset, rbool *stop);
typedef void (^RexMachoObjcClassBlock)(const RexMachoObjcClass *cls, rbool *stop);
typedef void (^RexMachoObjcMethodBlock)(const RexMachoObjcMethod *method, rbool *stop);
typedef void (^RexMachoArchBlock)(const RexMachoArch *arch, rbool *stop);
typedef void (^RexMachoFixupBlock)(const RexMachoFixup *fixup, rbool *stop);
typedef void (^RexMachoVmOffsetBlock)(ruint64 vmoffset, rbool *stop);
typedef void (^RexMachoIndirectSymbolBlock)(const RexMachoIndirectSymbol *symbol, rbool *stop);
#endif

/* ═══════════════════════ ① 构造 · 释放 · 判别 · 向下转换 ═══════════════════════
 * 构造一律返回**基类**:结构 API 直接可调。形态独有能力经带检测的向下转换取得(不符返 NULL)。
 * 转换返回**同一对象的别名视图**,不另行 free;生命周期只由 rex_macho_free 管。
 */

REX_API RexMacho *rex_macho_new_from_memory(RexAddress header);              /* 内存态,008 实现 */
REX_API RexMacho *rex_macho_new_from_file(const rchar *path);                /* 文件态,rex_inject */
REX_API RexMacho *rex_macho_new_from_file_for_arch(const rchar *path, ruint32 cpu_type, ruint32 cpu_subtype);
REX_API RexMacho *rex_macho_new_from_blob(rconstpointer bytes, rsize size);
REX_API void rex_macho_free(RexMacho *self);

REX_API RexMachoKind rex_macho_get_kind(RexMacho *self);
REX_API RexMachoImage *rex_macho_to_image(RexMacho *self);   /* 非内存态 → NULL */
REX_API RexMachoFile *rex_macho_to_file(RexMacho *self);     /* 非文件态 → NULL */

/* ═══════════════════════ ② 基类:结构(按名字,与形态/寻址无关) ═══════════════════════
 * 地址字段均为 preferred(未 slide);要按地址查走访问器。
 */

REX_API rbool rex_macho_is_dylib(RexMacho *self);
REX_API rbool rex_macho_is_main_executable(RexMacho *self);
REX_API rbool rex_macho_has_objc(RexMacho *self);
REX_API rbool rex_macho_is_encrypted(RexMacho *self);                        /* FairPlay */
REX_API RexAddress rex_macho_get_preferred_load_address(RexMacho *self);
REX_API rbool rex_macho_get_uuid(RexMacho *self, REX_OUT ruint8 output[16]);
REX_API const rchar *rex_macho_get_install_name(RexMacho *self);             /* 非 dylib → NULL */

/* dylib current_version(LC_ID_DYLIB),打包 u32(高16.次8.低8 = x.y.z)。非 dylib / 无 → false。 */
REX_API rbool rex_macho_get_current_version(RexMacho *self, REX_OUT ruint32 *output);

/* 入口点(LC_MAIN.entryoff;老二进制回退 LC_UNIXTHREAD 的 PC),镜像内偏移;仅主程序有。 */
REX_API rbool rex_macho_get_entry(RexMacho *self, REX_OUT ruint64 *output_vmoffset);

REX_API ruint32 rex_macho_get_segment_count(RexMacho *self);
REX_API rbool rex_macho_find_segment(RexMacho *self, const rchar *name, REX_OUT RexMachoSegment *output);
REX_API rbool rex_macho_find_section(RexMacho *self, const rchar *segment, const rchar *section, REX_OUT RexMachoSection *output);

REX_API ruint32 rex_macho_get_dependency_count(RexMacho *self);
REX_API const rchar *rex_macho_get_dependency_path(RexMacho *self, ruint32 ordinal);

REX_API rbool rex_macho_find_exported_symbol(RexMacho *self, const rchar *name, REX_OUT RexMachoSymbol *output);

#if REX_OS_DARWIN && defined(__BLOCKS__) && !defined(REX_NO_BLOCKS)
REX_API void rex_macho_enumerate_segments(RexMacho *self, RexMachoSegmentBlock block);
REX_API void rex_macho_enumerate_sections(RexMacho *self, RexMachoSectionBlock block);
REX_API void rex_macho_enumerate_commands(RexMacho *self, RexMachoCommandBlock block);
REX_API void rex_macho_enumerate_dependencies(RexMacho *self, RexMachoDylibBlock block);
REX_API void rex_macho_enumerate_symbols(RexMacho *self, RexMachoSymbolBlock block);            /* 全符号表:含私有/本地 */
REX_API void rex_macho_enumerate_defined_symbols(RexMacho *self, RexMachoSymbolBlock block);
REX_API void rex_macho_enumerate_exported_symbols(RexMacho *self, RexMachoSymbolBlock block);   /* 导出 trie:仅公开 */
REX_API void rex_macho_enumerate_function_starts(RexMacho *self, RexMachoFunctionStartBlock block);
#endif

/* ═══════════════════════ ③ 访问器:寻址(按地址) ═══════════════════════
 * 访问器 = 地址空间 + 取字节方式。取不到(该形态不支持此寻址)返 NULL。
 * 访问器随所属 RexMacho 存活,**不单独 free**。
 */

REX_API RexMachoAccessor *rex_macho_vm_accessor(RexMacho *self);     /* 内存态=运行时;文件态=preferred vmaddr */
REX_API RexMachoAccessor *rex_macho_file_accessor(RexMacho *self);   /* 仅文件态;内存态 → NULL */

/* 该地址是否落在本访问器的地址空间内(仅判归属,不含可读性)。 */
REX_API rbool rex_macho_accessor_contains(RexMachoAccessor *self, ruint64 address);

/*
 * 该范围在本访问器下是否**真能取到有意义的字节**。落在空间内 ≠ 可读,三类不可读:
 *   zerofill(__bss 等):文件态中不存在;
 *   FairPlay 加密段:文件态取到的是密文(内存态已解密,可读);
 *   非映射区 / 越界。
 */
REX_API rbool rex_macho_accessor_is_readable(RexMachoAccessor *self, ruint64 address, rsize size);

/* 取该地址处 size 字节的借用视图;不可读(见 is_readable)→ bytes=NULL。 */
REX_API RexMachoBytes rex_macho_accessor_read(RexMachoAccessor *self, ruint64 address, rsize size);
/*
 * 便利:按名字取整节字节(= find_section + read,在本访问器的地址空间内)。
 * 注意 zerofill 节(如 __bss):内存态可读(映射的清零页),文件态**文件中不存在** → bytes=NULL。
 */
REX_API RexMachoBytes rex_macho_section_content(RexMachoAccessor *self, const rchar *segment, const rchar *section);
/*
 * 跨地址空间转换(如 vmaddr ↔ file offset)。失败返 false:
 * zerofill / __PAGEZERO 在文件中不存在;非映射区无 VM 地址。
 */
REX_API rbool rex_macho_accessor_translate(RexMachoAccessor *self, ruint64 address,
                                           RexMachoAccessor *target, REX_OUT ruint64 *output_address);

/* 地址 → 定位结果(地址空间由访问器钉死)。 */
REX_API rbool rex_macho_lookup_command(RexMachoAccessor *acc, ruint64 address, REX_OUT RexMachoCommandField *output);
REX_API rbool rex_macho_lookup_linkedit(RexMachoAccessor *acc, ruint64 address, REX_OUT RexMachoLinkeditRegion *output);
REX_API rbool rex_macho_lookup_section(RexMachoAccessor *acc, ruint64 address, REX_OUT RexMachoSection *output);
REX_API rbool rex_macho_lookup_objc_method(RexMachoAccessor *acc, ruint64 address, REX_OUT RexMachoObjcMethod *output);
REX_API rbool rex_macho_lookup_objc_class(RexMachoAccessor *acc, ruint64 address, REX_OUT RexMachoObjcClass *output);
REX_API rbool rex_macho_lookup_objc_ivar(RexMachoAccessor *acc, ruint64 address, REX_OUT RexMachoObjcIvar *output);
REX_API const rchar *rex_macho_resolve_objc_stub(RexMachoAccessor *acc, ruint64 address);

/* 间接指针槽:落在 __got / __stubs 内 → 解出该槽符号/目标(走间接符号表,不依赖 fixup 链)。 */
REX_API rbool rex_macho_lookup_indirect_symbol(RexMachoAccessor *acc, ruint64 address, REX_OUT RexMachoIndirectSymbol *output);

/*
 * 以下枚举读的是**镜像内存储的指针值**(__objc_classlist / __mod_init_func / fixup 链),
 * 这些值在内存态已 fixup(可直接跟)、在文件态未 fixup(chained 下是链式编码值,须解码),
 * 故必须经访问器按其地址空间与 fixup 状态解析,不能挂基类。
 */
#if REX_OS_DARWIN && defined(__BLOCKS__) && !defined(REX_NO_BLOCKS)
REX_API void rex_macho_enumerate_objc_classes(RexMachoAccessor *acc, RexMachoObjcClassBlock block);
REX_API void rex_macho_enumerate_objc_methods(RexMachoAccessor *acc, RexMachoObjcMethodBlock block);
REX_API void rex_macho_enumerate_initializers(RexMachoAccessor *acc, RexMachoVmOffsetBlock block);
REX_API void rex_macho_enumerate_terminators(RexMachoAccessor *acc, RexMachoVmOffsetBlock block);
/*
 * fixup 枚举:**实践上只对文件态有意义** —— 链式 fixup 一旦应用,链结构即被真实指针覆盖,
 * 已加载镜像中已不复存在(opcode 式的 __LINKEDIT 信息仍在,但语义是"当初做过什么")。
 */
REX_API void rex_macho_enumerate_fixups(RexMachoAccessor *acc, RexMachoFixupBlock block);
/*
 * 间接指针槽枚举(__got / __stubs / __la_symbol_ptr):喂消费方的 imports / bindings。
 * 走间接符号表(LC_DYSYMTAB + 节 reserved1/2),不依赖 fixup 链 → 内存态可读。
 */
REX_API void rex_macho_enumerate_indirect_symbols(RexMachoAccessor *acc, RexMachoIndirectSymbolBlock block);
#endif

/* ═══════════════════════ ④ 形态独有 ═══════════════════════ */

/* ── 内存态 ── */
REX_API RexAddress rex_macho_image_get_header(RexMachoImage *self);          /* 运行时 header 地址 */
REX_API ruintptr rex_macho_image_get_slide(RexMachoImage *self);
REX_API rbool rex_macho_image_get_range(RexMachoImage *self, REX_OUT RexMemoryRange *output);
REX_API rbool rex_macho_image_is_in_shared_cache(RexMachoImage *self);

/*
 * ── 文件态(rex_inject 实现;008 定契约)──
 * fat 目前按"构造时选定一个 slice"处理(new_from_file_for_arch),对象恒代表**单个 slice**。
 * 扩展点:若将来需要**把 fat 当容器操作**(提取/比对多 slice),再加 `RexMachoFat` 类型,
 * 与本组并存;当前这套不阻塞。
 */
REX_API rbool rex_macho_file_is_fat(RexMachoFile *self);      /* 源文件是否为 fat(本对象仍是单 slice) */
REX_API RexMachoArch rex_macho_file_get_arch(RexMachoFile *self);
#if REX_OS_DARWIN && defined(__BLOCKS__) && !defined(REX_NO_BLOCKS)
/* 构造前先看文件里有哪些架构(静态:直接给 path)。 */
REX_API void rex_macho_enumerate_file_archs(const rchar *path, RexMachoArchBlock block);
#endif

/* ═══════════════════════ ⑤ 共享缓存:当前进程 ═══════════════════════
 * 作用域限定为**本进程已映射的那个 dyld 共享缓存**(故为进程级函数,不挂具体镜像)。
 * 扩展点:若将来要**离线解析一个共享缓存文件**(拆缓存、跨设备分析),那是另一个容器格式,
 * 应另立 `RexDyldCache` 对象(new_from_file / 枚举其中镜像 / 取子镜像的 RexMacho),
 * 本组 `current_` 命名即为其预留命名空间,届时二者并存不冲突。
 */

REX_API rbool rex_macho_current_shared_cache_get_range(REX_OUT RexMemoryRange *output);
REX_API rbool rex_macho_current_shared_cache_contains(RexAddress address);

#ifdef __cplusplus
}
#endif

#endif /* REX_MACHO_H */
