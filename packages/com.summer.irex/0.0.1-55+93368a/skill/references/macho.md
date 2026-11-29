# Mach-O 格式解析（`rexmacho.h`）

`#include <IREX/rexmacho.h>` 提供 Darwin 专属的**纯解析、零缓存、只读** Mach-O 解析器，同时支持**内存态镜像**、**磁盘文件（含 fat）**与**内存 blob**，以及当前进程共享缓存范围查询。

---

## 1. 核心架构：三层分离

| 层次 | 类型 | 职责 |
|---|---|---|
| **① 结构元数据** | `RexMacho *` | 段/节/符号/依赖/load command/UUID/install_name 等元信息；地址字段均为 **preferred（未加 slide）** |
| **② 访问器（寻址+取字节）** | `RexMachoAccessor *` | `vm_accessor`（内存态=运行时地址，文件态=preferred vmaddr）与 `file_accessor`（仅文件态）；负责读字节、地址互转、按地址 lookup、解已/未 fixup 指针 |
| **③ 形态独有** | `RexMachoImage *` / `RexMachoFile *` | 通过 `rex_macho_to_image` / `rex_macho_to_file` 向下转换（别名视图，**不要单独 free**） |

---

## 2. 构造、释放与转换

```c
RexMacho *rex_macho_new_from_memory(RexAddress header);
RexMacho *rex_macho_new_from_file(const rchar *path);
RexMacho *rex_macho_new_from_file_for_arch(const rchar *path, ruint32 cpu_type, ruint32 cpu_subtype);
RexMacho *rex_macho_new_from_blob(rconstpointer bytes, rsize size);
void rex_macho_free(RexMacho *self);

RexMachoKind rex_macho_get_kind(RexMacho *self);  /* REX_MACHO_KIND_IMAGE / FILE */
RexMachoImage *rex_macho_to_image(RexMacho *self); /* 不符返 NULL，勿 free */
RexMachoFile *rex_macho_to_file(RexMacho *self);   /* 不符返 NULL，勿 free */
```

---

## 3. 基类结构查询（preferred 地址）

- 基本属性：`rex_macho_is_dylib`、`rex_macho_is_main_executable`、`rex_macho_has_objc`、`rex_macho_is_encrypted`、`rex_macho_get_preferred_load_address`、`rex_macho_get_uuid`、`rex_macho_get_install_name`、`rex_macho_get_current_version`、`rex_macho_get_entry`
- 段/节/依赖/导出：`rex_macho_get_segment_count`、`rex_macho_find_segment`、`rex_macho_find_section`、`rex_macho_get_dependency_count`、`rex_macho_get_dependency_path`、`rex_macho_find_exported_symbol`
- Block 枚举（`__BLOCKS__` 且未定义 `REX_NO_BLOCKS`）：
  - `rex_macho_enumerate_segments` / `sections` / `commands` / `dependencies`
  - `rex_macho_enumerate_symbols`（全 nlist，含私有/本地） / `defined_symbols` / `exported_symbols`（仅导出 trie）
  - `rex_macho_enumerate_function_starts`

---

## 4. 访问器（按地址取字节 / 转换 / Lookup / ObjC）

```c
RexMachoAccessor *rex_macho_vm_accessor(RexMacho *self);    /* 随 RexMacho 存活，勿 free */
RexMachoAccessor *rex_macho_file_accessor(RexMacho *self);  /* 仅文件态，内存态返 NULL */
```

- 空间与读字节：
  - `rex_macho_accessor_contains(acc, addr)`
  - `rex_macho_accessor_is_readable(acc, addr, size)`（zerofill `__bss` 与 FairPlay 加密文件段为不可读）
  - `rex_macho_accessor_read(acc, addr, size)` → `RexMachoBytes`（借用视图，`bytes == NULL` 表示不可读）
  - `rex_macho_section_content(acc, seg, sec)` → 整节借用字节
  - `rex_macho_accessor_translate(src_acc, addr, dst_acc, &out_addr)` → `vmaddr ↔ file_offset` 互转
- 地址定位（Lookup）：
  - `rex_macho_lookup_command` / `linkedit` / `section`
  - `rex_macho_lookup_objc_method` / `objc_class` / `objc_ivar` / `resolve_objc_stub`
  - `rex_macho_lookup_indirect_symbol`（`__got` / `__stubs` / `__la_symbol_ptr`，走 `LC_DYSYMTAB` 间接符号表，内存态亦可用）
- 指针表枚举（Block）：
  - `rex_macho_enumerate_objc_classes` / `objc_methods` / `initializers` / `terminators` / `fixups`（实践上用于文件态）/ `indirect_symbols`

---

## 5. 形态独有与共享缓存

- **内存态**（`RexMachoImage *`）：`rex_macho_image_get_header`、`rex_macho_image_get_slide`、`rex_macho_image_get_range`、`rex_macho_image_is_in_shared_cache`
- **文件态**（`RexMachoFile *`）：`rex_macho_file_is_fat`、`rex_macho_file_get_arch`、`rex_macho_enumerate_file_archs(path, block)`
- **当前进程共享缓存**：`rex_macho_current_shared_cache_get_range(&out)`、`rex_macho_current_shared_cache_contains(addr)`

---

## 6. 常见坑

- **不要在 `dyld` `add_image` 回调里做深解析**（持加载器锁），延后到查询时解析。
- **`find_segment` / `find_section` 返回的是未加 slide 的 preferred 地址**；要运行时地址请加 `rex_macho_image_get_slide` 或直接用 `rex_module`。
- **ObjC 解析是静态编译期归属**：swizzle 后仍返回编译期方法名；运行时动态构造的方法 `selector == NULL`。
