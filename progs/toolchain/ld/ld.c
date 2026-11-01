/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/* !DEFINES!

$define %type ld_object as loaded ELF64 relocatable object
$define %type ld_global as resolved global symbol
$define %type ld_context as linker state
$define %func main as start with args int, char **, char **
$define %func ld_read_file as function with args const char *, uint8_t **, size_t *
$define %func ld_load_object as function with args ld_context *, const char *
$define %func ld_merge_sections as function with args ld_context *
$define %func ld_apply_relocations as function with args ld_context *
$define %func ld_emit_native_trampoline as function with args ld_context *

*/

/* !SPACE!

$space %internal ld_init, ld_free, ld_error, ld_align
$space %internal ld_read_file, ld_section_name, ld_load_object
$space %internal ld_output_buffer, ld_section_size, ld_align_output
$space %internal ld_classify_section, ld_merge_sections, ld_layout
$space %internal ld_resolve_symbol, ld_find_global, ld_add_global
$space %internal ld_collect_globals, ld_patch_value, ld_apply_relocations
$space %internal ld_find_named_symbol, ld_find_entry
$space %internal ld_arg_looks_object, ld_set_native_target
$space %internal ld_emit_native_trampoline, ld_patch_native_trampoline
$space %internal ld_usage
$space %export main

*/

#include <libelf.h>
#include <libemit.h>

/*
 * On a system that has permission bits a linked program has to be executable;
 * the toolchain of this system itself has none, so the call is only made where
 * there is a system call for it.
 */
#if defined(__unix__) || defined(__linux__) || defined(__APPLE__)
#include <sys/stat.h>
#define LD_HAVE_CHMOD 1
#else
#define LD_HAVE_CHMOD 0
#endif
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LD_MAX_OBJECTS	64
#define LD_MAX_GLOBALS	1024
#define LD_MAX_ARCHIVES	16
#define LD_MAX_MEMBERS	256
#define LD_MAX_LIB_PATHS	16
#define LD_MAX_DYNDEPS	16	/* shared libraries given on the command line */
#define LD_MAX_NEEDED	16	/* distinct sonames in the dynamic section */
#define LD_MAX_DYNSYMS	512	/* entries of the output symbol table */
#define LD_MAX_GOTS	512	/* global offset table slots */
#define LD_DEFAULT_INTERP "/usr/lib/drld"
#define LD_DYNSYM_SIZE	24
#define LD_DYN_SIZE	16
#define LD_DYN_PLT0	16	/* the first stub, the one that is not a symbol */

typedef struct ld_archive {
	const char	*path;
	uint8_t		*data;
	size_t		size;
	int		member_count;
	int		loaded[LD_MAX_MEMBERS];
	size_t		member_off[LD_MAX_MEMBERS];
	size_t		member_size[LD_MAX_MEMBERS];
	char		member_name[LD_MAX_MEMBERS][32];
} ld_archive;

#define LD_OUT_NONE	0
#define LD_OUT_TEXT	1
#define LD_OUT_RODATA	2
#define LD_OUT_DATA	3
#define LD_OUT_BSS	4
#define LD_OUT_COUNT	5

typedef struct ld_object {
	const char	*path;
	uint8_t		*data;
	size_t		size;
	uint32_t	*sym_map;	/* -r: this object's symbols in the output */
	elf64_ehdr	*ehdr;
	elf64_shdr	*shdrs;
	const char	*shstr;
	elf64_sym	*symtab;
	const char	*strtab;
	uint16_t	*section_kind;
	uint64_t	*section_off;
	size_t		sym_count;
} ld_object;

typedef struct ld_global {
	const char	*name;
	ld_object	*obj;
	uint32_t	sym_index;
	uint64_t	value;
	int		weak;
	int		common;		/* a tentative definition, in .bss */
	uint64_t	size;
	uint64_t	align;
} ld_global;

/*
 * A shared library on the command line.  Only its dynamic symbol table and the
 * hash tables that find a name in it are read: the code of the library is not
 * copied into the output, the loader maps the library itself.
 */
typedef struct ld_dynlib {
	const char	*path;
	uint8_t		*data;
	size_t		size;
	elf64_sym	*dynsym;
	size_t		dynsym_count;
	const char	*dynstr;
	size_t		dynstr_size;
	uint32_t	*sysv_hash;
	uint32_t	*gnu_hash;
	const char	*soname;
} ld_dynlib;

/* One entry of the output's dynamic symbol table: something exported or wanted. */
typedef struct ld_dynsym {
	const char	*name;
	uint32_t	name_off;	/* the offset of the name in .dynstr */
	ld_object	*obj;		/* an export: where it is defined */
	uint32_t	sym_index;
	uint8_t		type;		/* STT_FUNC, STT_OBJECT, ... */
	int		weak;
	int		import;		/* from a shared library, not from here */
	int		got;		/* the slot index in the got, or -1 */
	uint64_t	value;		/* an export: the address in this output */
	uint32_t	hash;		/* the gnu hash of the name */
} ld_dynsym;

typedef struct ld_got {
	const char	*name;
	int		dyn;		/* the dynamic symbol it belongs to */
	int		import;
	int		plt_needed;	/* a call goes through a stub */
	uint64_t	addr;		/* the address of the slot */
	uint64_t	plt;		/* imports: the address of the stub */
	uint32_t	plt_index;	/* imports: 1 based, the stub after plt0 */
} ld_got;

typedef struct ld_context {
	ld_object	objects[LD_MAX_OBJECTS];
	ld_global	globals[LD_MAX_GLOBALS];
	ld_archive	archives[LD_MAX_ARCHIVES];
	const char	*lib_paths[LD_MAX_LIB_PATHS];
	int		lib_path_count;
	int		archive_count;
	emit_buf	text;
	emit_buf	rodata;
	emit_buf	data;
	const char	*output;
	const char	*entry_name;
	const char	*native_target_name;
	uint64_t	base_vaddr;
	uint64_t	native_target_addr;
	uint64_t	native_trampoline_off;
	uint64_t	native_trampoline_target_off;
	uint64_t	native_trampoline_entry;
	uint64_t	out_vaddr[LD_OUT_COUNT];
	uint64_t	out_align[LD_OUT_COUNT];
	uint64_t	bss_size;
	int		object_count;
	int		global_count;
	int		native_enabled;
	int		native_target_is_addr;
	int		weak_pending;	/* the symbol being added is weak */
	int		common_pending;	/* ... and it is a common symbol */
	int		relocatable;	/* -r: merge into one object */
	int		defsym_count;
	char		*defsyms[LD_MAX_LIB_PATHS];
	int		undef_count;
	const char	*undef_names[LD_MAX_LIB_PATHS];
	const char	*map_file;
	const char	*text_addr_opt;
	const char	*data_addr_opt;
	const char	*bss_addr_opt;
	uint64_t	data_vaddr;
	uint64_t	bss_vaddr;
	int		errors;

	/* a dynamic output: a program for the loader, or a library for it */
	ld_dynlib	dynlibs[LD_MAX_DYNDEPS];
	int		dynlib_count;
	ld_dynsym	dynsyms[LD_MAX_DYNSYMS];
	int		dynsym_count;
	ld_got		gots[LD_MAX_GOTS];
	int		got_count;
	int		import_count;
	int		dynamic;	/* -pie or -shared */
	int		shared;		/* -shared: a library, not a program */
	int		static_link;	/* -static: never take a shared library */
	const char	*dynamic_linker;
	const char	*soname;
	const char	*runpath;
	uint32_t	needed_off[LD_MAX_NEEDED];
	const char	*needed[LD_MAX_NEEDED];
	int		needed_count;
	uint32_t	soname_off, runpath_off;
	emit_buf	interp;
	emit_buf	sysv_hash;
	emit_buf	gnu_hash;
	emit_buf	dynsym_buf;
	emit_buf	dynstr;
	emit_buf	rela_dyn;
	emit_buf	rela_plt;
	emit_buf	plt;
	emit_buf	got;
	emit_buf	dyn_sec;
	uint64_t	interp_vaddr, hash_vaddr, gnu_hash_vaddr, dynsym_vaddr;
	uint64_t	dynstr_vaddr, rela_dyn_vaddr, rela_plt_vaddr;
	uint64_t	plt_vaddr, got_vaddr, dynamic_vaddr;
	uint64_t	hash_size, gnu_hash_size, dynsym_size, dynstr_size;
	uint64_t	rela_dyn_size, rela_plt_size, plt_size;
	uint64_t	got_plt_size, got_size, dynamic_size;
	int		rela_dyn_count, rela_plt_count;
	/* what the loader needs to find a name in this output */
	uint32_t	hash_buckets, gnu_buckets, gnu_bloom, gnu_symoffset;
	uint32_t	dynstr_symbols;
} ld_context;

static void	ld_init(ld_context *ctx);
static void	ld_free(ld_context *ctx);
static int	ld_error(ld_context *ctx, const char *fmt, ...);
static uint64_t	ld_align(uint64_t value, uint64_t align);
static int	ld_read_file(const char *path, uint8_t **out, size_t *out_size);
static const char *ld_section_name(ld_object *obj, uint16_t section);
static int	ld_load_object(ld_context *ctx, const char *path);
static int	ld_setup_object(ld_context *ctx, ld_object *obj,
		    const char *path, int quiet);
static int	ld_take_object(ld_context *ctx, const char *path, uint8_t *data,
		    size_t size);
static int	ld_open_archive(ld_context *ctx, const char *path);
static int	ld_resolve_archives(ld_context *ctx);
static int	ld_find_library(ld_context *ctx, const char *name, char *out,
		    size_t cap, int *is_shared);
static int	ld_allocate_common(ld_context *ctx);
static void	ld_finalize_common(ld_context *ctx);
static int	ld_add_defsyms(ld_context *ctx);
static int	ld_write_exec_output(ld_context *ctx, uint64_t entry);
static int	ld_write_map(ld_context *ctx, uint64_t entry);
static int	ld_write_relocatable_output(ld_context *ctx);
static int	ld_arg_looks_archive(const char *arg);
static emit_buf	*ld_output_buffer(ld_context *ctx, uint16_t kind);
static uint64_t	ld_section_size(ld_context *ctx, uint16_t kind);
static int	ld_align_output(ld_context *ctx, uint16_t kind, uint64_t align);
static uint16_t	ld_classify_section(elf64_shdr *shdr);
static int	ld_merge_sections(ld_context *ctx);
static void	ld_layout(ld_context *ctx);
static int	ld_resolve_symbol(ld_context *ctx, ld_object *obj,
		    uint32_t sym_index, uint64_t *out);
static int	ld_find_global(ld_context *ctx, const char *name);
static int	ld_add_global(ld_context *ctx, const char *name,
		    ld_object *obj, uint32_t sym_index, uint64_t value);
static int	ld_collect_globals(ld_context *ctx);
static int	ld_patch_value(ld_context *ctx, uint16_t kind, uint64_t off,
		    uint32_t type, int64_t value);
static int	ld_apply_relocations(ld_context *ctx);
static int	ld_find_named_symbol(ld_context *ctx, const char *name,
		    uint64_t *value);
static int	ld_find_entry(ld_context *ctx, uint64_t *entry);
static int	ld_arg_looks_object(const char *arg);
static int	ld_set_native_target(ld_context *ctx, const char *target);
static int	ld_emit_native_trampoline(ld_context *ctx);
static int	ld_patch_native_trampoline(ld_context *ctx);
static int	ld_is_shared_object(const char *path);
static int	ld_load_dynlib(ld_context *ctx, const char *path);
static int	ld_dynlib_find(ld_dynlib *lib, const char *name, elf64_sym **out);
static uint32_t	ld_gnu_hash(const char *name);
static uint32_t	ld_elf_hash(const char *name);
static const char *ld_base_name(const char *path);
static int	ld_name_defined(ld_context *ctx, const char *name);
static int	ld_got_find(ld_context *ctx, const char *name);
static int	ld_got_add(ld_context *ctx, const char *name, int import);
static int	ld_dyn_collect(ld_context *ctx);
static int	ld_dyn_add(ld_context *ctx, const char *name, ld_object *obj,
		    uint32_t sym_index, uint8_t type, int weak, int import);
static int	ld_dyn_find(ld_context *ctx, const char *name);
static int	ld_dyn_before(const ld_dynsym *a, const ld_dynsym *b,
		    uint32_t buckets);
static void	ld_dyn_sort(ld_context *ctx);
static int	ld_dyn_values(ld_context *ctx);
static int	ld_dyn_tables(ld_context *ctx);
static int	ld_dyn_dynamic(ld_context *ctx);
static int	ld_dyn_absolute(ld_context *ctx, uint64_t place,
		    const char *name, uint64_t value, int64_t addend);
static int	ld_dyn_resolve(ld_context *ctx, ld_object *obj, uint32_t sym_index,
		    uint32_t type, uint64_t *out);
static int	ld_rela(emit_buf *buf, uint64_t offset, uint32_t type,
		    uint32_t sym, int64_t addend);
static void	ld_layout_dynamic(ld_context *ctx);
static int	ld_pad(FILE *fp, uint64_t target);
static int	ld_write_dynamic_output(ld_context *ctx, uint64_t entry);
static void	ld_usage(void);

static void
ld_init(ld_context *ctx)
{
	memset(ctx, 0, sizeof(*ctx));
	ctx->output = "a.out";
	ctx->entry_name = "_start";
	ctx->base_vaddr = 0x400000;
	ctx->dynamic_linker = LD_DEFAULT_INTERP;
	ctx->out_align[LD_OUT_TEXT] = 16;
	ctx->out_align[LD_OUT_RODATA] = 8;
	ctx->out_align[LD_OUT_DATA] = 8;
	ctx->out_align[LD_OUT_BSS] = 8;
	emit_buf_init(&ctx->text);
	emit_buf_init(&ctx->rodata);
	emit_buf_init(&ctx->data);
	emit_buf_init(&ctx->interp);
	emit_buf_init(&ctx->sysv_hash);
	emit_buf_init(&ctx->gnu_hash);
	emit_buf_init(&ctx->dynsym_buf);
	emit_buf_init(&ctx->dynstr);
	emit_buf_init(&ctx->rela_dyn);
	emit_buf_init(&ctx->rela_plt);
	emit_buf_init(&ctx->plt);
	emit_buf_init(&ctx->got);
	emit_buf_init(&ctx->dyn_sec);
}

static void
ld_free(ld_context *ctx)
{
	ld_object	*obj;
	int		i;

	for (i = 0; i < ctx->object_count; i++) {
		obj = &ctx->objects[i];
		free(obj->data);
		free(obj->section_kind);
		free(obj->section_off);
		free(obj->sym_map);
	}
	for (i = 0; i < ctx->archive_count; i++) {
		free(ctx->archives[i].data);
	}
	for (i = 0; i < ctx->dynlib_count; i++) {
		free(ctx->dynlibs[i].data);
	}
	emit_buf_free(&ctx->text);
	emit_buf_free(&ctx->rodata);
	emit_buf_free(&ctx->data);
	emit_buf_free(&ctx->interp);
	emit_buf_free(&ctx->sysv_hash);
	emit_buf_free(&ctx->gnu_hash);
	emit_buf_free(&ctx->dynsym_buf);
	emit_buf_free(&ctx->dynstr);
	emit_buf_free(&ctx->rela_dyn);
	emit_buf_free(&ctx->rela_plt);
	emit_buf_free(&ctx->plt);
	emit_buf_free(&ctx->got);
	emit_buf_free(&ctx->dyn_sec);
}

static int
ld_error(ld_context *ctx, const char *fmt, ...)
{
	va_list	ap;

	fprintf(stderr, "ld: error: ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr, "\n");
	ctx->errors++;
	return (-1);
}

static uint64_t
ld_align(uint64_t value, uint64_t align)
{
	if (align <= 1) {
		return (value);
	}
	return ((value + align - 1) & ~(align - 1));
}

static int
ld_read_file(const char *path, uint8_t **out, size_t *out_size)
{
	FILE	*fp;
	uint8_t	*buf;
	long	size;

	fp = fopen(path, "rb");
	if (!fp) {
		return (-1);
	}
	if (fseek(fp, 0, SEEK_END) != 0) {
		fclose(fp);
		return (-1);
	}
	size = ftell(fp);
	if (size < 0 || fseek(fp, 0, SEEK_SET) != 0) {
		fclose(fp);
		return (-1);
	}
	buf = malloc((size_t)size);
	if (!buf) {
		fclose(fp);
		return (-1);
	}
	if (fread(buf, 1, (size_t)size, fp) != (size_t)size) {
		free(buf);
		fclose(fp);
		return (-1);
	}
	fclose(fp);
	*out = buf;
	*out_size = (size_t)size;
	return (0);
}

static const char *
ld_section_name(ld_object *obj, uint16_t section)
{
	if (!obj || section >= obj->ehdr->e_shnum) {
		return ("");
	}
	return (obj->shstr + obj->shdrs[section].sh_name);
}

/*
 * Validates one object and sets up its tables.  `quiet` is for the probe of an
 * archive member that may not be an object at all.
 */
static int
ld_setup_object(ld_context *ctx, ld_object *obj, const char *path, int quiet)
{
	elf64_shdr	*symtab, *strtab, *shstr;
	uint64_t	end;
	int		i;

	obj->path = path;
	if (!elf64_ident_is_valid(obj->data, obj->size) ||
	    obj->size < sizeof(elf64_ehdr)) {
		return (quiet ? -1 : ld_error(ctx, "%s is not ELF64", path));
	}
	obj->ehdr = (elf64_ehdr *)obj->data;
	if (obj->ehdr->e_type != ELF64_ET_REL ||
	    obj->ehdr->e_machine != ELF64_EM_X86_64) {
		return (quiet ? -1 : ld_error(ctx, "%s is not x86_64 relocatable "
		    "ELF", path));
	}
	if (obj->ehdr->e_shentsize != sizeof(elf64_shdr)) {
		return (quiet ? -1 : ld_error(ctx, "%s has unsupported section "
		    "headers", path));
	}
	end = obj->ehdr->e_shoff +
	    (uint64_t)obj->ehdr->e_shnum * sizeof(elf64_shdr);
	if (end > obj->size || obj->ehdr->e_shstrndx >= obj->ehdr->e_shnum) {
		return (quiet ? -1 : ld_error(ctx, "%s has bad section "
		    "headers", path));
	}
	obj->shdrs = (elf64_shdr *)(obj->data + obj->ehdr->e_shoff);
	shstr = &obj->shdrs[obj->ehdr->e_shstrndx];
	if (shstr->sh_offset + shstr->sh_size > obj->size) {
		return (quiet ? -1 : ld_error(ctx, "%s has bad shstrtab",
		    path));
	}
	obj->shstr = (const char *)(obj->data + shstr->sh_offset);
	obj->section_kind = calloc(obj->ehdr->e_shnum, sizeof(uint16_t));
	obj->section_off = calloc(obj->ehdr->e_shnum, sizeof(uint64_t));
	if (!obj->section_kind || !obj->section_off) {
		return (quiet ? -1 : ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < obj->ehdr->e_shnum; i++) {
		if (obj->shdrs[i].sh_type != ELF64_SHT_SYMTAB) {
			continue;
		}
		symtab = &obj->shdrs[i];
		if (symtab->sh_link >= obj->ehdr->e_shnum) {
			return (quiet ? -1 : ld_error(ctx, "%s has bad symtab "
			    "link", path));
		}
		strtab = &obj->shdrs[symtab->sh_link];
		if (strtab->sh_type != ELF64_SHT_STRTAB ||
		    symtab->sh_entsize != sizeof(elf64_sym)) {
			return (quiet ? -1 : ld_error(ctx, "%s has bad symbol "
			    "tables", path));
		}
		if (symtab->sh_offset + symtab->sh_size > obj->size ||
		    strtab->sh_offset + strtab->sh_size > obj->size) {
			return (quiet ? -1 : ld_error(ctx, "%s has bad symbol "
			    "tables", path));
		}
		obj->symtab = (elf64_sym *)(obj->data + symtab->sh_offset);
		obj->sym_count = symtab->sh_size / sizeof(elf64_sym);
		obj->strtab = (const char *)(obj->data + strtab->sh_offset);
		break;
	}
	return (0);
}

/* Takes ownership of the bytes of one already read object. */
static int
ld_take_object(ld_context *ctx, const char *path, uint8_t *data, size_t size)
{
	ld_object	*obj;

	if (ctx->object_count >= LD_MAX_OBJECTS) {
		return (ld_error(ctx, "too many input objects"));
	}
	obj = &ctx->objects[ctx->object_count];
	memset(obj, 0, sizeof(*obj));
	obj->data = data;
	obj->size = size;
	if (ld_setup_object(ctx, obj, path, 0) != 0) {
		return (-1);
	}
	ctx->object_count++;
	return (0);
}

static int
ld_load_object(ld_context *ctx, const char *path)
{
	uint8_t	*data;
	size_t	size;

	if (ld_read_file(path, &data, &size) != 0) {
		return (ld_error(ctx, "cannot read %s", path));
	}
	return (ld_take_object(ctx, path, data, size));
}

static emit_buf *
ld_output_buffer(ld_context *ctx, uint16_t kind)
{
	if (kind == LD_OUT_TEXT) {
		return (&ctx->text);
	}
	if (kind == LD_OUT_RODATA) {
		return (&ctx->rodata);
	}
	if (kind == LD_OUT_DATA) {
		return (&ctx->data);
	}
	return (NULL);
}

static uint64_t
ld_section_size(ld_context *ctx, uint16_t kind)
{
	emit_buf	*buf;

	if (kind == LD_OUT_BSS) {
		return (ctx->bss_size);
	}
	buf = ld_output_buffer(ctx, kind);
	return (buf ? buf->size : 0);
}

static int
ld_align_output(ld_context *ctx, uint16_t kind, uint64_t align)
{
	emit_buf	*buf;

	if (align <= 1) {
		return (0);
	}
	if (kind < LD_OUT_COUNT && align > ctx->out_align[kind]) {
		ctx->out_align[kind] = align;
	}
	if (kind == LD_OUT_BSS) {
		ctx->bss_size = ld_align(ctx->bss_size, align);
		return (0);
	}
	buf = ld_output_buffer(ctx, kind);
	if (!buf) {
		return (-1);
	}
	return (emit_buf_align(buf, (size_t)align, 0));
}

static uint16_t
ld_classify_section(elf64_shdr *shdr)
{
	if ((shdr->sh_flags & ELF64_SHF_ALLOC) == 0) {
		return (LD_OUT_NONE);
	}
	if (shdr->sh_type == ELF64_SHT_NOBITS) {
		return (LD_OUT_BSS);
	}
	if ((shdr->sh_flags & ELF64_SHF_EXECINSTR) != 0) {
		return (LD_OUT_TEXT);
	}
	if ((shdr->sh_flags & ELF64_SHF_WRITE) != 0) {
		return (LD_OUT_DATA);
	}
	return (LD_OUT_RODATA);
}

static int
ld_merge_sections(ld_context *ctx)
{
	ld_object	*obj;
	elf64_shdr	*shdr;
	emit_buf	*buf;
	uint16_t	kind;
	int		i, j;

	for (i = 0; i < ctx->object_count; i++) {
		obj = &ctx->objects[i];
		for (j = 1; j < obj->ehdr->e_shnum; j++) {
			shdr = &obj->shdrs[j];
			kind = ld_classify_section(shdr);
			if (kind == LD_OUT_NONE) {
				continue;
			}
			if (shdr->sh_type != ELF64_SHT_PROGBITS &&
			    shdr->sh_type != ELF64_SHT_NOBITS) {
				continue;
			}
			if (ld_align_output(ctx, kind, shdr->sh_addralign) != 0) {
				return (ld_error(ctx, "out of memory"));
			}
			obj->section_kind[j] = kind;
			obj->section_off[j] = ld_section_size(ctx, kind);
			if (shdr->sh_type == ELF64_SHT_NOBITS) {
				ctx->bss_size += shdr->sh_size;
				continue;
			}
			if (shdr->sh_offset + shdr->sh_size > obj->size) {
				return (ld_error(ctx, "%s: bad section %s",
				    obj->path, ld_section_name(obj, j)));
			}
			buf = ld_output_buffer(ctx, kind);
			if (!buf || emit_buf_write(buf, obj->data +
			    shdr->sh_offset, (size_t)shdr->sh_size) != 0) {
				return (ld_error(ctx, "out of memory"));
			}
		}
	}
	return (0);
}

/*
 * The addresses of the four output sections.
 *
 * Read only data and the data start on a page of their own, because each of them
 * is a segment with its own permissions, and a segment has to start on a page for
 * a loader to map it.  -Ttext, -Tdata and -Tbss override the computed addresses.
 */
static void
ld_layout(ld_context *ctx)
{
	ctx->out_vaddr[LD_OUT_TEXT] = ctx->base_vaddr;
	ctx->out_vaddr[LD_OUT_RODATA] = ld_align(ctx->out_vaddr[LD_OUT_TEXT] +
	    ctx->text.size, 0x1000);
	ctx->out_vaddr[LD_OUT_DATA] = ctx->rodata.size != 0 ?
	    ld_align(ctx->out_vaddr[LD_OUT_RODATA] + ctx->rodata.size,
	    0x1000) : ctx->out_vaddr[LD_OUT_RODATA];
	if (ctx->data_vaddr != 0) {
		ctx->out_vaddr[LD_OUT_DATA] = ctx->data_vaddr;
	}
	ctx->out_vaddr[LD_OUT_BSS] = ld_align(ctx->out_vaddr[LD_OUT_DATA] +
	    ctx->data.size, ctx->out_align[LD_OUT_BSS] ?
	    ctx->out_align[LD_OUT_BSS] : 8);
	if (ctx->bss_vaddr != 0) {
		ctx->out_vaddr[LD_OUT_BSS] = ctx->bss_vaddr;
	}
}

static int
ld_resolve_symbol(ld_context *ctx, ld_object *obj, uint32_t sym_index,
    uint64_t *out)
{
	elf64_sym	*sym;
	const char	*name;
	uint16_t	kind;
	int		global;

	if (!obj->symtab || sym_index >= obj->sym_count) {
		return (ld_error(ctx, "%s: bad symbol index", obj->path));
	}
	sym = &obj->symtab[sym_index];
	if (sym->st_shndx == ELF64_SHN_ABS) {
		*out = sym->st_value;
		return (0);
	}
	if (sym->st_shndx == ELF64_SHN_UNDEF) {
		if (ELF64_ST_BIND(sym->st_info) == ELF64_STB_WEAK) {
			/* A weak reference to something that is not there is 0. */
			*out = 0;
			return (0);
		}
		name = obj->strtab + sym->st_name;
		global = ld_find_global(ctx, name);
		if (global < 0) {
			return (ld_error(ctx, "%s: undefined symbol '%s'",
			    obj->path, name));
		}
		*out = ctx->globals[global].value;
		return (0);
	}
	if (sym->st_shndx == ELF64_SHN_COMMON) {
		name = obj->strtab + sym->st_name;
		global = ld_find_global(ctx, name);
		if (global < 0) {
			return (ld_error(ctx, "%s: common symbol '%s' was not "
			    "allocated", obj->path, name));
		}
		*out = ctx->globals[global].value;
		return (0);
	}
	if (sym->st_shndx >= obj->ehdr->e_shnum) {
		return (ld_error(ctx, "%s: bad symbol section", obj->path));
	}
	kind = obj->section_kind[sym->st_shndx];
	if (kind == LD_OUT_NONE) {
		return (ld_error(ctx, "%s: symbol in discarded section",
		    obj->path));
	}
	*out = ctx->out_vaddr[kind] + obj->section_off[sym->st_shndx] +
	    sym->st_value;
	return (0);
}

static int
ld_find_global(ld_context *ctx, const char *name)
{
	int	i;

	for (i = 0; i < ctx->global_count; i++) {
		if (strcmp(ctx->globals[i].name, name) == 0) {
			return (i);
		}
	}
	return (-1);
}

static int
ld_add_global(ld_context *ctx, const char *name, ld_object *obj,
    uint32_t sym_index, uint64_t value)
{
	ld_global	*global;
	int		existing;

	existing = ld_find_global(ctx, name);
	if (existing >= 0) {
		/*
		 * A weak definition gives way to a strong one, and two weak
		 * definitions are not a conflict either.
		 */
		if (ctx->globals[existing].weak && !ctx->weak_pending) {
			ctx->globals[existing].obj = obj;
			ctx->globals[existing].sym_index = sym_index;
			ctx->globals[existing].value = value;
			ctx->globals[existing].weak = 0;
			return (0);
		}
		if (ctx->globals[existing].weak || ctx->weak_pending) {
			return (0);
		}
		return (ld_error(ctx, "duplicate symbol '%s'", name));
	}
	if (ctx->global_count >= LD_MAX_GLOBALS) {
		return (ld_error(ctx, "too many global symbols"));
	}
	global = &ctx->globals[ctx->global_count++];
	global->name = name;
	global->obj = obj;
	global->sym_index = sym_index;
	global->value = value;
	global->weak = ctx->weak_pending;
	global->common = ctx->common_pending;
	global->size = 0;
	global->align = 0;
	return (0);
}

static int
ld_collect_globals(ld_context *ctx)
{
	ld_object	*obj;
	elf64_sym	*sym;
	const char	*name;
	uint64_t	value;
	size_t		i;
	int		j;

	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		if (!obj->symtab) {
			continue;
		}
		for (i = 1; i < obj->sym_count; i++) {
			int	bind;

			sym = &obj->symtab[i];
			bind = ELF64_ST_BIND(sym->st_info);
			if ((bind != ELF64_STB_GLOBAL &&
			    bind != ELF64_STB_WEAK) ||
			    sym->st_shndx == ELF64_SHN_UNDEF ||
			    sym->st_shndx == ELF64_SHN_COMMON) {
				/* Common symbols were placed in .bss. */
				continue;
			}
			name = obj->strtab + sym->st_name;
			if (!name || name[0] == '\0') {
				continue;
			}
			ctx->weak_pending = (bind == ELF64_STB_WEAK);
			ctx->common_pending =
			    (sym->st_shndx == ELF64_SHN_COMMON);
			if (ld_resolve_symbol(ctx, obj, (uint32_t)i,
			    &value) != 0) {
				ctx->weak_pending = 0;
				ctx->common_pending = 0;
				return (-1);
			}
			if (ld_add_global(ctx, name, obj, (uint32_t)i,
			    value) != 0) {
				ctx->weak_pending = 0;
				ctx->common_pending = 0;
				return (-1);
			}
			ctx->weak_pending = 0;
			ctx->common_pending = 0;
		}
	}
	return (0);
}

static int
ld_patch_value(ld_context *ctx, uint16_t kind, uint64_t off, uint32_t type,
    int64_t value)
{
	emit_buf	*buf;
	uint64_t	v64;
	uint32_t	v32u;
	uint16_t	v16;
	uint8_t		v8;
	int32_t		v32;

	if (type == ELF64_R_X86_64_NONE) {
		return (0);
	}
	buf = ld_output_buffer(ctx, kind);
	if (!buf) {
		return (ld_error(ctx, "relocation targets .bss"));
	}
	if (off > buf->size) {
		return (ld_error(ctx, "relocation outside section"));
	}
	switch (type) {
	case ELF64_R_X86_64_64:
		v64 = (uint64_t)value;
		if (off + sizeof(v64) > buf->size ||
		    emit_buf_write_at(buf, (size_t)off, &v64,
		    sizeof(v64)) != 0) {
			return (ld_error(ctx, "relocation outside section"));
		}
		return (0);
	case ELF64_R_X86_64_32:
		if (value < 0 || (uint64_t)value > UINT32_MAX) {
			return (ld_error(ctx, "R_X86_64_32 overflow"));
		}
		v32u = (uint32_t)value;
		if (off + sizeof(v32u) > buf->size ||
		    emit_buf_write_at(buf, (size_t)off, &v32u,
		    sizeof(v32u)) != 0) {
			return (ld_error(ctx, "relocation outside section"));
		}
		return (0);
	case ELF64_R_X86_64_32S:
	case ELF64_R_X86_64_PC32:
	case ELF64_R_X86_64_PLT32:
		if (value < INT32_MIN || value > INT32_MAX) {
			return (ld_error(ctx, "R_X86_64_%s overflow",
			    type == ELF64_R_X86_64_32S ? "32S" :
			    type == ELF64_R_X86_64_PC32 ? "PC32" : "PLT32"));
		}
		v32 = (int32_t)value;
		if (off + sizeof(v32) > buf->size ||
		    emit_buf_write_at(buf, (size_t)off, &v32,
		    sizeof(v32)) != 0) {
			return (ld_error(ctx, "relocation outside section"));
		}
		return (0);
	case ELF64_R_X86_64_16:
	case ELF64_R_X86_64_PC16:
		v16 = (uint16_t)value;
		if (off + sizeof(v16) > buf->size ||
		    emit_buf_write_at(buf, (size_t)off, &v16,
		    sizeof(v16)) != 0) {
			return (ld_error(ctx, "relocation outside section"));
		}
		return (0);
	case ELF64_R_X86_64_8:
	case ELF64_R_X86_64_PC8:
		v8 = (uint8_t)value;
		if (off + sizeof(v8) > buf->size ||
		    emit_buf_write_at(buf, (size_t)off, &v8,
		    sizeof(v8)) != 0) {
			return (ld_error(ctx, "relocation outside section"));
		}
		return (0);
	case ELF64_R_X86_64_PC64:
		v64 = (uint64_t)value;
		if (off + sizeof(v64) > buf->size ||
		    emit_buf_write_at(buf, (size_t)off, &v64,
		    sizeof(v64)) != 0) {
			return (ld_error(ctx, "relocation outside section"));
		}
		return (0);
	default:
		return (ld_error(ctx, "unsupported relocation type %d", type));
	}
}

static int
ld_apply_relocations(ld_context *ctx)
{
	ld_object	*obj;
	elf64_shdr	*shdr;
	elf64_rela	*rela;
	uint64_t	s, p, place;
	uint32_t	sym, type;
	uint16_t	kind;
	size_t		count, i;
	int		j, k;

	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		for (k = 1; k < obj->ehdr->e_shnum; k++) {
			shdr = &obj->shdrs[k];
			if (shdr->sh_type != ELF64_SHT_RELA) {
				continue;
			}
			if (shdr->sh_info >= obj->ehdr->e_shnum ||
			    shdr->sh_offset + shdr->sh_size > obj->size) {
				return (ld_error(ctx, "%s: bad relocation section",
				    obj->path));
			}
			if (shdr->sh_entsize != sizeof(elf64_rela) ||
			    (shdr->sh_size % sizeof(elf64_rela)) != 0) {
				return (ld_error(ctx, "%s: bad relocation entries",
				    obj->path));
			}
			kind = obj->section_kind[shdr->sh_info];
			if (kind == LD_OUT_NONE) {
				continue;
			}
			rela = (elf64_rela *)(obj->data + shdr->sh_offset);
			count = shdr->sh_size / sizeof(elf64_rela);
			for (i = 0; i < count; i++) {
				const char	*name;

				sym = ELF64_R_SYM(rela[i].r_info);
				type = ELF64_R_TYPE(rela[i].r_info);
				if (type == ELF64_R_X86_64_NONE) {
					continue;
				}
				if (ld_dyn_resolve(ctx, obj, sym, type,
				    &s) != 0) {
					return (-1);
				}
				place = obj->section_off[shdr->sh_info] +
				    rela[i].r_offset;
				p = ctx->out_vaddr[kind] + place;
				if (type == ELF64_R_X86_64_GOTPCREL ||
				    type == ELF64_R_X86_64_GOTPCRELX ||
				    type == ELF64_R_X86_64_REX_GOTPCRELX) {
					if (ld_patch_value(ctx, kind, place,
					    ELF64_R_X86_64_PC32,
					    (int64_t)(s + rela[i].r_addend - p))
					    != 0) {
						return (-1);
					}
					continue;
				}
				if (type == ELF64_R_X86_64_64 && ctx->dynamic) {
					name = (sym < obj->sym_count) ?
					    obj->strtab +
					    obj->symtab[sym].st_name : "";
					if (ld_patch_value(ctx, kind, place,
					    ELF64_R_X86_64_64,
					    (int64_t)(s + rela[i].r_addend)) != 0 ||
					    ld_dyn_absolute(ctx, place, name,
					    s, rela[i].r_addend) != 0) {
						return (-1);
					}
					continue;
				}
				if (type == ELF64_R_X86_64_PC32 ||
				    type == ELF64_R_X86_64_PLT32) {
					if (ld_patch_value(ctx, kind, place, type,
					    (int64_t)(s + rela[i].r_addend - p)) != 0) {
						return (-1);
					}
				} else {
					if (ld_patch_value(ctx, kind, place, type,
					    (int64_t)(s + rela[i].r_addend)) != 0) {
						return (-1);
					}
				}
			}
		}
	}
	return (0);
}

static int
ld_find_named_symbol(ld_context *ctx, const char *find, uint64_t *value)
{
	ld_object	*obj;
	elf64_sym	*sym;
	const char	*name;
	size_t		i;
	int		j, global;

	global = ld_find_global(ctx, find);
	if (global >= 0) {
		*value = ctx->globals[global].value;
		return (0);
	}
	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		if (!obj->symtab) {
			continue;
		}
		for (i = 1; i < obj->sym_count; i++) {
			sym = &obj->symtab[i];
			name = obj->strtab + sym->st_name;
			if (strcmp(name, find) != 0 ||
			    sym->st_shndx == ELF64_SHN_UNDEF) {
				continue;
			}
			return (ld_resolve_symbol(ctx, obj, (uint32_t)i,
			    value));
		}
	}
	return (-1);
}

static int
ld_find_entry(ld_context *ctx, uint64_t *entry)
{
	int	errors;

	errors = ctx->errors;
	if (ld_find_named_symbol(ctx, ctx->entry_name, entry) == 0) {
		return (0);
	}
	if (ctx->errors != errors) {
		return (-1);
	}
	return (ld_error(ctx, "entry symbol '%s' not found",
	    ctx->entry_name));
}

static int
ld_arg_looks_object(const char *arg)
{
	size_t	len;

	if (!arg) {
		return (0);
	}
	len = strlen(arg);
	if (len >= 2 && strcmp(arg + len - 2, ".o") == 0) {
		return (1);
	}
	if (len >= 4 && strcmp(arg + len - 4, ".obj") == 0) {
		return (1);
	}
	return (0);
}

static int
ld_set_native_target(ld_context *ctx, const char *target)
{
	char		*end;
	unsigned long	addr;

	ctx->native_enabled = 1;
	if (!target || target[0] == '\0') {
		return (0);
	}
	addr = strtoul(target, &end, 0);
	if (end != target && *end == '\0') {
		ctx->native_target_is_addr = 1;
		ctx->native_target_addr = (uint64_t)addr;
		ctx->native_target_name = NULL;
		return (0);
	}
	ctx->native_target_is_addr = 0;
	ctx->native_target_name = target;
	return (0);
}

static int
ld_emit_native_trampoline(ld_context *ctx)
{
	static const uint8_t head[] = {
		0x57,                         /* push %rdi */
		0x56,                         /* push %rsi */
		0x52,                         /* push %rdx */
		0x48, 0xc7, 0xc0, 0xff, 0xff, 0x00, 0x00,
		0x48, 0x31, 0xff,             /* xor %rdi, %rdi */
		0x0f, 0x05,                   /* syscall */
		0x5a,                         /* pop %rdx */
		0x5e,                         /* pop %rsi */
		0x5f,                         /* pop %rdi */
		0x49, 0xbb                    /* movabs target, %r11 */
	};
	static const uint8_t tail[] = {
		0x41, 0xff, 0xe3              /* jmp *%r11 */
	};
	uint64_t	zero;

	zero = 0;
	if (emit_buf_align(&ctx->text, 16, 0) != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	ctx->native_trampoline_off = ctx->text.size;
	ctx->native_trampoline_target_off = ctx->text.size + sizeof(head);
	if (emit_buf_write(&ctx->text, head, sizeof(head)) != 0 ||
	    emit_buf_write(&ctx->text, &zero, sizeof(zero)) != 0 ||
	    emit_buf_write(&ctx->text, tail, sizeof(tail)) != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	return (0);
}

static int
ld_patch_native_trampoline(ld_context *ctx)
{
	const char	*target_name;
	uint64_t	target;
	int		errors;

	if (!ctx->native_enabled) {
		return (0);
	}
	if (ctx->native_target_is_addr) {
		target = ctx->native_target_addr;
	} else {
		target_name = ctx->native_target_name ?
		    ctx->native_target_name : ctx->entry_name;
		errors = ctx->errors;
		if (ld_find_named_symbol(ctx, target_name, &target) != 0) {
			if (ctx->errors != errors) {
				return (-1);
			}
			return (ld_error(ctx, "native target '%s' not found",
			    target_name));
		}
	}
	ctx->native_trampoline_entry = ctx->out_vaddr[LD_OUT_TEXT] +
	    ctx->native_trampoline_off;
	if (emit_buf_write_at(&ctx->text,
	    (size_t)ctx->native_trampoline_target_off, &target,
	    sizeof(target)) != 0) {
		return (ld_error(ctx, "cannot patch native trampoline"));
	}
	return (0);
}

static int
ld_allocate_common(ld_context *ctx)
{
	ld_object	*obj;
	elf64_sym	*sym;
	const char	*name;
	uint64_t	align, size;
	int		j, g;
	size_t		i;

	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		if (!obj->symtab) {
			continue;
		}
		for (i = 1; i < obj->sym_count; i++) {
			sym = &obj->symtab[i];
			if (sym->st_shndx != ELF64_SHN_COMMON) {
				continue;
			}
			if (ELF64_ST_BIND(sym->st_info) == ELF64_STB_LOCAL) {
				continue;
			}
			name = obj->strtab + sym->st_name;
			if (!name || name[0] == '\0') {
				continue;
			}
			align = sym->st_value ? sym->st_value : 1;
			size = sym->st_size;
			g = ld_find_global(ctx, name);
			if (g >= 0) {
				/* The biggest reservation wins. */
				if (size > ctx->globals[g].size) {
					ctx->bss_size = ld_align(
					    ctx->globals[g].value + size, 8);
					ctx->globals[g].size = size;
				}
				continue;
			}
			ctx->bss_size = ld_align(ctx->bss_size, align);
			if (ld_add_global(ctx, name, obj, (uint32_t)i,
			    ctx->bss_size) != 0) {
				return (-1);
			}
			ctx->globals[ctx->global_count - 1].common = 1;
			ctx->globals[ctx->global_count - 1].size = size;
			ctx->globals[ctx->global_count - 1].align = align;
			ctx->bss_size += size;
			if (align > ctx->out_align[LD_OUT_BSS]) {
				ctx->out_align[LD_OUT_BSS] = align;
			}
		}
	}
	return (0);
}

/* Common symbols live in .bss, whose address was only known after the layout. */
static void
ld_finalize_common(ld_context *ctx)
{
	int	i;

	for (i = 0; i < ctx->global_count; i++) {
		if (ctx->globals[i].common) {
			ctx->globals[i].value += ctx->out_vaddr[LD_OUT_BSS];
		}
	}
}

/*
 * Archives.
 *
 * An archive is a sequence of members with a 60 byte header each; the linker
 * takes a member only if it defines a symbol that something already loaded
 * refers to and nobody defines yet, and repeats the scan because a member that
 * comes in can pull in another one.
 */
static int
ld_open_archive(ld_context *ctx, const char *path)
{
	ld_archive	*ar;
	uint8_t		*data;
	size_t		size, off;

	if (ctx->archive_count >= LD_MAX_ARCHIVES) {
		return (ld_error(ctx, "too many archives"));
	}
	if (ld_read_file(path, &data, &size) != 0) {
		return (ld_error(ctx, "cannot read %s", path));
	}
	if (size < 8 || memcmp(data, "!<arch>\n", 8) != 0) {
		free(data);
		return (ld_error(ctx, "%s is not an archive", path));
	}
	ar = &ctx->archives[ctx->archive_count++];
	memset(ar, 0, sizeof(*ar));
	ar->path = path;
	ar->data = data;
	ar->size = size;
	off = 8;
	while (off + 60 <= size && ar->member_count < LD_MAX_MEMBERS) {
		char		*name;
		unsigned long	msize;
		size_t		name_len, i;

		name = (char *)data + off;
		msize = strtoul((char *)data + off + 48, NULL, 10);
		if (off + 60 + msize > size) {
			break;
		}
		name_len = 0;
		while (name_len < 16 && name[name_len] != ' ' &&
		    name[name_len] != '/') {
			name_len++;
		}
		if (name_len >= sizeof(ar->member_name[0])) {
			name_len = sizeof(ar->member_name[0]) - 1;
		}
		for (i = 0; i < name_len; i++) {
			ar->member_name[ar->member_count][i] = name[i];
		}
		ar->member_name[ar->member_count][name_len] = '\0';
		ar->member_off[ar->member_count] = off + 60;
		ar->member_size[ar->member_count] = msize;
		ar->member_count++;
		off += 60 + msize;
		if ((off & 1) != 0) {
			off++;
		}
	}
	return (0);
}

/* Whether any loaded object refers to `name` without defining it. */
static int
ld_symbol_wanted(ld_context *ctx, const char *name)
{
	ld_object	*obj;
	elf64_sym	*sym;
	size_t		i;
	int		j, defined;

	defined = 0;
	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		if (!obj->symtab) {
			continue;
		}
		for (i = 1; i < obj->sym_count; i++) {
			sym = &obj->symtab[i];
			if (strcmp(obj->strtab + sym->st_name, name) != 0) {
				continue;
			}
			if (sym->st_shndx == ELF64_SHN_UNDEF) {
				continue;
			}
			defined = 1;
		}
	}
	if (defined) {
		return (0);
	}
	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		if (!obj->symtab) {
			continue;
		}
		for (i = 1; i < obj->sym_count; i++) {
			sym = &obj->symtab[i];
			if (sym->st_shndx != ELF64_SHN_UNDEF) {
				continue;
			}
			if (strcmp(obj->strtab + sym->st_name, name) == 0) {
				return (1);
			}
		}
	}
	/* "-u name" asks for a member even when nothing refers to it. */
	for (j = 0; j < ctx->undef_count; j++) {
		if (strcmp(ctx->undef_names[j], name) == 0) {
			return (1);
		}
	}
	return (0);
}

/* Whether this archive member defines something that is wanted. */
static int
ld_member_wanted(ld_context *ctx, const uint8_t *data, size_t size)
{
	ld_object	probe;
	elf64_sym	*sym;
	size_t		i;

	memset(&probe, 0, sizeof(probe));
	probe.data = (uint8_t *)data;
	probe.size = size;
	if (ld_setup_object(ctx, &probe, "<member>", 1) != 0) {
		/* Not an object: the archive index or a name table. */
		return (0);
	}
	for (i = 1; i < probe.sym_count; i++) {
		sym = &probe.symtab[i];
		if (sym->st_shndx == ELF64_SHN_UNDEF) {
			continue;
		}
		if (ELF64_ST_BIND(sym->st_info) == ELF64_STB_LOCAL) {
			continue;
		}
		if (ld_symbol_wanted(ctx, probe.strtab + sym->st_name)) {
			return (1);
		}
	}
	return (0);
}

static int
ld_resolve_archives(ld_context *ctx)
{
	ld_archive	*ar;
	uint8_t		*copy;
	char		name[64];
	int		progress, a, m;

	do {
		progress = 0;
		for (a = 0; a < ctx->archive_count; a++) {
			ar = &ctx->archives[a];
			for (m = 0; m < ar->member_count; m++) {
				if (ar->loaded[m]) {
					continue;
				}
				if (!ld_member_wanted(ctx, ar->data +
				    ar->member_off[m], ar->member_size[m])) {
					continue;
				}
				ar->loaded[m] = 1;
				progress = 1;
				if (ctx->object_count >= LD_MAX_OBJECTS) {
					return (ld_error(ctx, "too many input "
					    "objects"));
				}
				copy = malloc(ar->member_size[m]);
				if (copy == NULL) {
					return (ld_error(ctx, "out of memory"));
				}
				memcpy(copy, ar->data + ar->member_off[m],
				    ar->member_size[m]);
				snprintf(name, sizeof(name), "%s(%s)", ar->path,
				    ar->member_name[m]);
				if (ld_take_object(ctx, name, copy,
				    ar->member_size[m]) != 0) {
					free(copy);
					return (-1);
				}
			}
		}
	} while (progress);
	return (0);
}

/*
 * Finds "lib<name>.so" or "lib<name>.a" in the -L directories.  A shared library
 * is preferred, the way every linker does it, unless -static says otherwise.
 */
static int
ld_find_library(ld_context *ctx, const char *name, char *out, size_t cap,
    int *is_shared)
{
	static const char *const suffixes[] = { ".so", ".a" };
	const char	*dir;
	FILE		*probe;
	size_t		len;
	int		i, s, first;

	for (i = 0; i < ctx->lib_path_count; i++) {
		dir = ctx->lib_paths[i];
		len = strlen(dir);
		first = ctx->static_link ? 1 : 0;
		for (s = first; s < 2; s++) {
			if (len > 0 && dir[len - 1] == '/') {
				snprintf(out, cap, "%slib%s%s", dir, name,
				    suffixes[s]);
			} else {
				snprintf(out, cap, "%s/lib%s%s", dir, name,
				    suffixes[s]);
			}
			probe = fopen(out, "rb");
			if (probe != NULL) {
				fclose(probe);
				*is_shared = (s == 0);
				return (0);
			}
		}
	}
	return (ld_error(ctx, "cannot find library '%s'", name));
}

/*
 * The executable.
 *
 * Three segments instead of one: the code is readable and executable, the read
 * only data is readable, and the data and the bss are writable.  A loader that
 * honours the flags - and an operating system that cares about write xor
 * execute - can then treat the text of a program as read only, which a single
 * read/write/execute segment would not allow.
 */
static int
ld_write_exec_output(ld_context *ctx, uint64_t entry)
{
	elf64_ehdr		ehdr;
	elf64_phdr		phdrs[3];
	elf64_shdr		shdrs[6];
	elf64_shdr		shstr_shdr;
	char			shstr[64];
	uint64_t		text_v, rodata_v, data_v, bss_v;
	uint64_t		text_end, rodata_end, data_end;
	uint64_t		file_text, file_rodata, file_data, file_end;
	uint64_t		shoff;
	uint16_t		phnum, shnum;
	FILE			*fp;
	int			rc;

	text_v = ctx->out_vaddr[LD_OUT_TEXT];
	text_end = text_v + ctx->text.size;
	(void)text_end;
	(void)rodata_end;
	(void)data_end;
	rodata_v = ctx->out_vaddr[LD_OUT_RODATA];
	rodata_end = rodata_v + ctx->rodata.size;
	data_v = ctx->out_vaddr[LD_OUT_DATA];
	data_end = data_v + ctx->data.size;
	bss_v = ctx->out_vaddr[LD_OUT_BSS];

	phnum = 2;
	if (ctx->rodata.size != 0) {
		phnum = 3;
	}
	file_text = 0x1000;
	file_rodata = ctx->rodata.size != 0 ? file_text + (rodata_v - text_v) :
	    0;
	file_data = file_text + (data_v - text_v);
	file_end = file_data + ctx->data.size;

	memset(phdrs, 0, sizeof(phdrs));
	phdrs[0].p_type = ELF64_PT_LOAD;
	phdrs[0].p_flags = ELF64_PF_R | ELF64_PF_X;
	phdrs[0].p_offset = file_text;
	phdrs[0].p_vaddr = text_v;
	phdrs[0].p_paddr = text_v;
	phdrs[0].p_filesz = ctx->text.size;
	phdrs[0].p_memsz = ctx->text.size;
	phdrs[0].p_align = 0x1000;
	if (ctx->rodata.size != 0) {
		phdrs[1].p_type = ELF64_PT_LOAD;
		phdrs[1].p_flags = ELF64_PF_R;
		phdrs[1].p_offset = file_rodata;
		phdrs[1].p_vaddr = rodata_v;
		phdrs[1].p_paddr = rodata_v;
		phdrs[1].p_filesz = ctx->rodata.size;
		phdrs[1].p_memsz = ctx->rodata.size;
		phdrs[1].p_align = 0x1000;
	}
	phdrs[phnum - 1].p_type = ELF64_PT_LOAD;
	phdrs[phnum - 1].p_flags = ELF64_PF_R | ELF64_PF_W;
	phdrs[phnum - 1].p_offset = file_data;
	phdrs[phnum - 1].p_vaddr = data_v;
	phdrs[phnum - 1].p_paddr = data_v;
	phdrs[phnum - 1].p_filesz = ctx->data.size;
	phdrs[phnum - 1].p_memsz = ctx->bss_size + ctx->data.size;
	phdrs[phnum - 1].p_align = 0x1000;

	memset(&ehdr, 0, sizeof(ehdr));
	ehdr.e_ident[0] = 0x7f;
	ehdr.e_ident[1] = 'E';
	ehdr.e_ident[2] = 'L';
	ehdr.e_ident[3] = 'F';
	ehdr.e_ident[4] = ELF64_ELFCLASS64;
	ehdr.e_ident[5] = ELF64_ELFDATA2LSB;
	ehdr.e_ident[6] = ELF64_EV_CURRENT;
	ehdr.e_ident[7] = ELF64_ELFOSABI_SYSV;
	ehdr.e_type = ELF64_ET_EXEC;
	ehdr.e_machine = ELF64_EM_X86_64;
	ehdr.e_version = ELF64_EV_CURRENT;
	ehdr.e_entry = entry;
	ehdr.e_phoff = sizeof(elf64_ehdr);
	ehdr.e_ehsize = sizeof(elf64_ehdr);
	ehdr.e_phentsize = sizeof(elf64_phdr);
	ehdr.e_phnum = phnum;

	/* Section headers, so that the output can be inspected. */
	memset(shdrs, 0, sizeof(shdrs));
	memset(shstr, 0, sizeof(shstr));
	strcpy(shstr, "\0.text\0.rodata\0.data\0.bss\0.shstrtab");
	shdrs[1].sh_name = 1;
	shdrs[1].sh_type = ELF64_SHT_PROGBITS;
	shdrs[1].sh_flags = ELF64_SHF_ALLOC | ELF64_SHF_EXECINSTR;
	shdrs[1].sh_addr = text_v;
	shdrs[1].sh_offset = file_text;
	shdrs[1].sh_size = ctx->text.size;
	shdrs[1].sh_addralign = 16;
	shdrs[2].sh_name = 7;
	shdrs[2].sh_type = ELF64_SHT_PROGBITS;
	shdrs[2].sh_flags = ELF64_SHF_ALLOC;
	shdrs[2].sh_addr = rodata_v;
	shdrs[2].sh_offset = file_rodata;
	shdrs[2].sh_size = ctx->rodata.size;
	shdrs[2].sh_addralign = 8;
	shdrs[3].sh_name = 15;
	shdrs[3].sh_type = ELF64_SHT_PROGBITS;
	shdrs[3].sh_flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	shdrs[3].sh_addr = data_v;
	shdrs[3].sh_offset = file_data;
	shdrs[3].sh_size = ctx->data.size;
	shdrs[3].sh_addralign = 8;
	shdrs[4].sh_name = 21;
	shdrs[4].sh_type = ELF64_SHT_NOBITS;
	shdrs[4].sh_flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	shdrs[4].sh_addr = bss_v;
	shdrs[4].sh_offset = file_end;
	shdrs[4].sh_size = ctx->bss_size;
	shdrs[4].sh_addralign = 8;
	shoff = ld_align(file_end, 8);
	memset(&shstr_shdr, 0, sizeof(shstr_shdr));
	shstr_shdr.sh_name = 27;
	shstr_shdr.sh_type = ELF64_SHT_STRTAB;
	shstr_shdr.sh_offset = shoff + 6 * sizeof(elf64_shdr);
	shstr_shdr.sh_size = sizeof(shstr);
	shstr_shdr.sh_addralign = 1;
	shnum = 6;
	ehdr.e_shoff = shoff;
	ehdr.e_shentsize = sizeof(elf64_shdr);
	ehdr.e_shnum = shnum;
	ehdr.e_shstrndx = 5;

	fp = fopen(ctx->output, "wb");
	if (fp == NULL) {
		return (-1);
	}
	rc = 0;
	if (fwrite(&ehdr, 1, sizeof(ehdr), fp) != sizeof(ehdr) ||
	    fwrite(phdrs, 1, sizeof(elf64_phdr) * phnum, fp) !=
	    sizeof(elf64_phdr) * phnum) {
		rc = -1;
	}
	/* The file has to be filled up to the first section byte. */
	while (rc == 0 && ftell(fp) < (long)file_text) {
		if (fputc(0, fp) == EOF) {
			rc = -1;
		}
	}
	if (rc == 0 && ctx->text.size != 0 &&
	    fwrite(ctx->text.data, 1, ctx->text.size, fp) != ctx->text.size) {
		rc = -1;
	}
	while (rc == 0 && ftell(fp) < (long)file_rodata) {
		if (fputc(0, fp) == EOF) {
			rc = -1;
		}
	}
	if (rc == 0 && ctx->rodata.size != 0 &&
	    fwrite(ctx->rodata.data, 1, ctx->rodata.size, fp) !=
	    ctx->rodata.size) {
		rc = -1;
	}
	while (rc == 0 && ftell(fp) < (long)file_data) {
		if (fputc(0, fp) == EOF) {
			rc = -1;
		}
	}
	if (rc == 0 && ctx->data.size != 0 &&
	    fwrite(ctx->data.data, 1, ctx->data.size, fp) != ctx->data.size) {
		rc = -1;
	}
	while (rc == 0 && ftell(fp) < (long)shoff) {
		if (fputc(0, fp) == EOF) {
			rc = -1;
		}
	}
	if (rc == 0 &&
	    fwrite(shdrs, 1, sizeof(elf64_shdr) * 5, fp) !=
	    sizeof(elf64_shdr) * 5) {
		rc = -1;
	}
	if (rc == 0 && fwrite(&shstr_shdr, 1, sizeof(shstr_shdr), fp) !=
	    sizeof(shstr_shdr)) {
		rc = -1;
	}
	if (rc == 0 && fwrite(shstr, 1, sizeof(shstr), fp) != sizeof(shstr)) {
		rc = -1;
	}
	if (fclose(fp) != 0) {
		rc = -1;
	}
#if LD_HAVE_CHMOD
	if (rc == 0 && chmod(ctx->output, 0755) != 0) {
		rc = -1;
	}
#endif
	if (rc != 0) {
		return (ld_error(ctx, "cannot write %s", ctx->output));
	}
	return (0);
}

/*
 * Dynamic linking.
 *
 * A shared library given on the command line is read for its dynamic symbol
 * table only: its code is not copied into the output, the loader maps the file
 * itself.  A reference from the program to a symbol of the library goes through
 * the global offset table, a call goes through the procedure linkage table,
 * which is one small stub per called symbol that jumps through its slot, and
 * the slots are filled in by the loader when the program starts.  This is what
 * makes an object file and a library into a program the loader can run.
 */

static uint32_t
ld_gnu_hash(const char *name)
{
	uint32_t	h;

	h = 5381;
	while (*name != '\0') {
		h = h * 33 + (uint8_t)*name++;
	}
	return (h);
}

static uint32_t
ld_elf_hash(const char *name)
{
	uint32_t	h, g;

	h = 0;
	while (*name != '\0') {
		h = (h << 4) + (uint8_t)*name++;
		g = h & 0xf0000000u;
		if (g != 0) {
			h ^= g >> 24;
		}
		h &= ~g;
	}
	return (h);
}

static const char *
ld_base_name(const char *path)
{
	const char	*base, *p;

	base = path;
	for (p = path; *p != '\0'; p++) {
		if (*p == '/') {
			base = p + 1;
		}
	}
	return (base);
}

/* Looks at the file header only, to tell a library from an object. */
static int
ld_is_shared_object(const char *path)
{
	elf64_ehdr	ehdr;
	FILE		*fp;
	int		rc;

	fp = fopen(path, "rb");
	if (fp == NULL) {
		return (0);
	}
	rc = fread(&ehdr, 1, sizeof(ehdr), fp) == sizeof(ehdr) &&
	    elf64_ident_is_valid(&ehdr, sizeof(ehdr)) &&
	    ehdr.e_type == ELF64_ET_DYN &&
	    ehdr.e_machine == ELF64_EM_X86_64;
	fclose(fp);
	return (rc);
}

/*
 * One name of a library.  The gnu hash table is tried first, as every library
 * of this system has one, and the sysv one is the fallback for a library built
 * by a linker that writes only that.
 */
static int
ld_dynlib_find(ld_dynlib *lib, const char *name, elf64_sym **out)
{
	elf64_sym	*sym;
	uint32_t	*bucket, *chain, nbucket, idx;
	uint64_t	*bloom;
	uint32_t	*buckets, *chains, nbuckets, symoffset;
	uint32_t	bloom_size, bloom_shift, hash;
	uint64_t	word, mask;

	if (lib->gnu_hash != NULL) {
		nbuckets = lib->gnu_hash[0];
		symoffset = lib->gnu_hash[1];
		bloom_size = lib->gnu_hash[2];
		bloom_shift = lib->gnu_hash[3];
		if (nbuckets != 0 && bloom_size != 0 && symoffset != 0) {
			bloom = (uint64_t *)(lib->gnu_hash + 4);
			buckets = (uint32_t *)(bloom + bloom_size);
			chains = buckets + nbuckets;
			hash = ld_gnu_hash(name);
			word = bloom[(hash / 64) % bloom_size];
			mask = (1UL << (hash % 64)) |
			    (1UL << ((hash >> bloom_shift) % 64));
			if ((word & mask) == mask) {
				idx = buckets[hash % nbuckets];
				while (idx >= symoffset &&
				    idx < lib->dynsym_count) {
					uint32_t	h2;

					h2 = chains[idx - symoffset];
					if (((h2 ^ hash) >> 1) == 0) {
						sym = &lib->dynsym[idx];
						if (sym->st_shndx !=
						    ELF64_SHN_UNDEF &&
						    strcmp(lib->dynstr +
						    sym->st_name,
						    name) == 0) {
							*out = sym;
							return (0);
						}
					}
					if ((h2 & 1) != 0) {
						break;
					}
					idx++;
				}
			}
		}
	}
	if (lib->sysv_hash != NULL) {
		nbucket = lib->sysv_hash[0];
		if (nbucket != 0) {
			bucket = lib->sysv_hash + 2;
			chain = bucket + nbucket;
			idx = bucket[ld_elf_hash(name) % nbucket];
			while (idx != 0 && idx < lib->dynsym_count) {
				sym = &lib->dynsym[idx];
				if (sym->st_shndx != ELF64_SHN_UNDEF &&
				    strcmp(lib->dynstr + sym->st_name, name) ==
				    0) {
					*out = sym;
					return (0);
				}
				idx = chain[idx];
			}
		}
	}
	return (-1);
}

static int
ld_load_dynlib(ld_context *ctx, const char *path)
{
	ld_dynlib	*lib;
	elf64_ehdr	*ehdr;
	elf64_shdr	*shdrs;
	elf64_shdr	*dynsym_sh, *dynstr_sh;
	uint8_t		*data;
	size_t		size, i;
	uint32_t	soname_off;
	int		j;

	if (ctx->static_link) {
		return (ld_error(ctx, "-static and %s: a static link cannot "
		    "use a shared library", path));
	}
	for (j = 0; j < ctx->dynlib_count; j++) {
		if (strcmp(ctx->dynlibs[j].path, path) == 0) {
			return (0);
		}
	}
	if (ctx->dynlib_count >= LD_MAX_DYNDEPS) {
		return (ld_error(ctx, "too many shared libraries"));
	}
	if (ld_read_file(path, &data, &size) != 0) {
		return (ld_error(ctx, "cannot read %s", path));
	}
	if (size < sizeof(elf64_ehdr) ||
	    !elf64_ident_is_valid(data, size)) {
		free(data);
		return (ld_error(ctx, "%s is not ELF64", path));
	}
	ehdr = (elf64_ehdr *)data;
	if (ehdr->e_type != ELF64_ET_DYN ||
	    ehdr->e_machine != ELF64_EM_X86_64) {
		free(data);
		return (ld_error(ctx, "%s is not an x86_64 shared object",
		    path));
	}
	if (ehdr->e_shoff == 0 || ehdr->e_shnum == 0 ||
	    ehdr->e_shoff + (uint64_t)ehdr->e_shnum * sizeof(elf64_shdr) >
	    size || ehdr->e_shstrndx >= ehdr->e_shnum) {
		free(data);
		return (ld_error(ctx, "%s has no usable section headers",
		    path));
	}
	shdrs = (elf64_shdr *)(data + ehdr->e_shoff);
	lib = &ctx->dynlibs[ctx->dynlib_count];
	memset(lib, 0, sizeof(*lib));
	lib->path = path;
	lib->data = data;
	lib->size = size;
	dynsym_sh = NULL;
	dynstr_sh = NULL;
	soname_off = 0;
	for (i = 1; i < ehdr->e_shnum; i++) {
		if (shdrs[i].sh_offset + shdrs[i].sh_size > size &&
		    shdrs[i].sh_type != ELF64_SHT_NOBITS) {
			free(data);
			return (ld_error(ctx, "%s has a bad section table",
			    path));
		}
		if (shdrs[i].sh_type == ELF64_SHT_DYNSYM) {
			dynsym_sh = &shdrs[i];
		} else if (shdrs[i].sh_type == ELF64_SHT_HASH) {
			lib->sysv_hash =
			    (uint32_t *)(data + shdrs[i].sh_offset);
		} else if (shdrs[i].sh_type == ELF64_SHT_GNU_HASH) {
			lib->gnu_hash =
			    (uint32_t *)(data + shdrs[i].sh_offset);
		} else if (shdrs[i].sh_type == ELF64_SHT_DYNAMIC) {
			elf64_dyn	*dyn;

			for (dyn = (elf64_dyn *)(data + shdrs[i].sh_offset);
			    (uint8_t *)dyn < data + shdrs[i].sh_offset +
			    shdrs[i].sh_size && dyn->d_tag != ELF64_DT_NULL;
			    dyn++) {
				if (dyn->d_tag == ELF64_DT_SONAME) {
					soname_off = (uint32_t)dyn->d_un.d_val;
				}
			}
		}
	}
	if (dynsym_sh == NULL || dynsym_sh->sh_link >= ehdr->e_shnum) {
		free(data);
		return (ld_error(ctx, "%s has no dynamic symbol table",
		    path));
	}
	dynstr_sh = &shdrs[dynsym_sh->sh_link];
	if (dynstr_sh->sh_type != ELF64_SHT_STRTAB ||
	    dynsym_sh->sh_entsize != sizeof(elf64_sym) ||
	    dynsym_sh->sh_offset + dynsym_sh->sh_size > size ||
	    dynstr_sh->sh_offset + dynstr_sh->sh_size > size) {
		free(data);
		return (ld_error(ctx, "%s has a bad dynamic symbol table",
		    path));
	}
	lib->dynsym = (elf64_sym *)(data + dynsym_sh->sh_offset);
	lib->dynsym_count = dynsym_sh->sh_size / sizeof(elf64_sym);
	lib->dynstr = (const char *)(data + dynstr_sh->sh_offset);
	lib->dynstr_size = dynstr_sh->sh_size;
	if (lib->sysv_hash == NULL && lib->gnu_hash == NULL) {
		free(data);
		return (ld_error(ctx, "%s has no hash table, nothing in it "
		    "could be found by name", path));
	}
	if (soname_off != 0 && soname_off < lib->dynstr_size) {
		lib->soname = lib->dynstr + soname_off;
	} else {
		/* Without a soname the loader looks for the file name. */
		lib->soname = ld_base_name(path);
	}
	ctx->dynlib_count++;
	return (0);
}

/* Whether some object of this link defines `name`. */
static int
ld_name_defined(ld_context *ctx, const char *name)
{
	ld_object	*obj;
	elf64_sym	*sym;
	size_t		i;
	int		j;

	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		if (obj->symtab == NULL) {
			continue;
		}
		for (i = 1; i < obj->sym_count; i++) {
			sym = &obj->symtab[i];
			if (sym->st_shndx == ELF64_SHN_UNDEF) {
				continue;
			}
			if (strcmp(obj->strtab + sym->st_name, name) == 0) {
				return (1);
			}
		}
	}
	return (0);
}

static int
ld_dyn_find(ld_context *ctx, const char *name)
{
	int	i;

	for (i = 0; i < ctx->dynsym_count; i++) {
		if (strcmp(ctx->dynsyms[i].name, name) == 0) {
			return (i);
		}
	}
	return (-1);
}

static int
ld_got_find(ld_context *ctx, const char *name)
{
	int	i;

	for (i = 0; i < ctx->got_count; i++) {
		if (strcmp(ctx->gots[i].name, name) == 0) {
			return (i);
		}
	}
	return (-1);
}

static int
ld_got_add(ld_context *ctx, const char *name, int import)
{
	ld_got	*got;

	if (ctx->got_count >= LD_MAX_GOTS) {
		return (ld_error(ctx, "too many global offset table entries"));
	}
	got = &ctx->gots[ctx->got_count];
	memset(got, 0, sizeof(*got));
	got->name = name;
	got->import = import;
	return (ctx->got_count++);
}

static int
ld_dyn_add(ld_context *ctx, const char *name, ld_object *obj,
    uint32_t sym_index, uint8_t type, int weak, int import)
{
	ld_dynsym	*dyn;
	int		got;

	if (ld_dyn_find(ctx, name) >= 0) {
		return (0);
	}
	if (ctx->dynsym_count >= LD_MAX_DYNSYMS) {
		return (ld_error(ctx, "too many dynamic symbols"));
	}
	dyn = &ctx->dynsyms[ctx->dynsym_count];
	memset(dyn, 0, sizeof(*dyn));
	dyn->name = name;
	dyn->obj = obj;
	dyn->sym_index = sym_index;
	dyn->type = type;
	dyn->weak = weak;
	dyn->import = import;
	dyn->got = -1;
	dyn->hash = ld_gnu_hash(name);
	ctx->dynsym_count++;
	if (import) {
		got = ld_got_add(ctx, name, 1);
		if (got < 0) {
			return (-1);
		}
		dyn->got = got;
		ctx->import_count++;
	}
	return (0);
}

/*
 * The first pass over the inputs: what this link has to offer a library, and
 * what it needs from one.  Both have to be known before the addresses, because
 * the size of the tables and of the stubs decides where the code goes.
 */
static int
ld_dyn_collect(ld_context *ctx)
{
	ld_object	*obj;
	elf64_shdr	*shdr;
	elf64_rela	*rela;
	elf64_sym	*sym;
	elf64_sym	*dsym;
	const char	*name;
	uint32_t	s, type;
	size_t		count, i;
	int		j, k, l, got, found, plt_needed;
	int		absolute;

	absolute = 0;
	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		if (obj->symtab == NULL) {
			continue;
		}
		for (i = 1; i < obj->sym_count; i++) {
			int	bind;

			sym = &obj->symtab[i];
			bind = ELF64_ST_BIND(sym->st_info);
			if (bind != ELF64_STB_GLOBAL &&
			    bind != ELF64_STB_WEAK) {
				continue;
			}
			if (sym->st_shndx == ELF64_SHN_UNDEF ||
			    ELF64_ST_TYPE(sym->st_info) == ELF64_STT_SECTION) {
				continue;
			}
			if (sym->st_shndx != ELF64_SHN_COMMON &&
			    sym->st_shndx != ELF64_SHN_ABS &&
			    (sym->st_shndx >= obj->ehdr->e_shnum ||
			    obj->section_kind[sym->st_shndx] == LD_OUT_NONE)) {
				continue;
			}
			name = obj->strtab + sym->st_name;
			if (name[0] == '\0') {
				continue;
			}
			if (ld_dyn_add(ctx, name, obj, (uint32_t)i,
			    ELF64_ST_TYPE(sym->st_info),
			    bind == ELF64_STB_WEAK, 0) != 0) {
				return (-1);
			}
		}
	}
	/*
	 * Every relocation that names an undefined symbol is a use of a
	 * library.  A relocation that names a defined one through the global
	 * offset table needs a slot of its own, whose content the loader writes
	 * from an address that is only known at run time.
	 */
	for (j = 0; j < ctx->object_count; j++) {
		obj = &ctx->objects[j];
		for (k = 1; k < obj->ehdr->e_shnum; k++) {
			shdr = &obj->shdrs[k];
			if (shdr->sh_type != ELF64_SHT_RELA ||
			    shdr->sh_info >= obj->ehdr->e_shnum) {
				continue;
			}
			if (shdr->sh_entsize != sizeof(elf64_rela) ||
			    shdr->sh_offset + shdr->sh_size > obj->size) {
				return (ld_error(ctx, "%s: bad relocation "
				    "section", obj->path));
			}
			rela = (elf64_rela *)(obj->data + shdr->sh_offset);
			count = shdr->sh_size / sizeof(elf64_rela);
			for (i = 0; i < count; i++) {
				s = ELF64_R_SYM(rela[i].r_info);
				type = ELF64_R_TYPE(rela[i].r_info);
				if (s == 0 || s >= obj->sym_count) {
					continue;
				}
				if (type == ELF64_R_X86_64_32 ||
				    type == ELF64_R_X86_64_32S) {
					return (ld_error(ctx, "%s: a 32 bit "
					    "absolute relocation cannot be "
					    "used in a position independent "
					    "output", obj->path));
				}
				if (type == ELF64_R_X86_64_64) {
					absolute++;
				}
				sym = &obj->symtab[s];
				name = obj->strtab + sym->st_name;
				if (sym->st_shndx != ELF64_SHN_UNDEF) {
					if (type == ELF64_R_X86_64_GOTPCREL ||
					    type ==
					    ELF64_R_X86_64_GOTPCRELX ||
					    type ==
					    ELF64_R_X86_64_REX_GOTPCRELX) {
						if (ld_got_find(ctx, name) < 0 &&
						    ld_got_add(ctx, name,
						    0) < 0) {
							return (-1);
						}
					}
					continue;
				}
				if (ld_name_defined(ctx, name) ||
				    ld_find_global(ctx, name) >= 0) {
					continue;
				}
				found = 0;
				dsym = NULL;
				for (l = 0; l < ctx->dynlib_count; l++) {
					if (ld_dynlib_find(&ctx->dynlibs[l],
					    name, &dsym) == 0) {
						found = 1;
						break;
					}
				}
				if (!found &&
				    ELF64_ST_BIND(sym->st_info) ==
				    ELF64_STB_WEAK) {
					continue;
				}
				if (!found && !ctx->shared) {
					return (ld_error(ctx, "%s: undefined "
					    "symbol '%s'", obj->path, name));
				}
				plt_needed = (type == ELF64_R_X86_64_PLT32 ||
				    type == ELF64_R_X86_64_PC32);
				if (ld_dyn_add(ctx, name, NULL, 0,
				    found ? ELF64_ST_TYPE(dsym->st_info) :
				    ELF64_STT_NOTYPE,
				    ELF64_ST_BIND(sym->st_info) ==
				    ELF64_STB_WEAK, 1) != 0) {
					return (-1);
				}
				got = ld_got_find(ctx, name);
				if (got < 0) {
					return (ld_error(ctx, "no slot for "
					    "'%s'", name));
				}
				if (plt_needed) {
					ctx->gots[got].plt_needed = 1;
				}
			}
		}
	}
	/*
	 * The size of everything the loader has to see.  The libraries that
	 * were given are named in the output; one entry per distinct soname.
	 */
	ctx->needed_count = 0;
	for (l = 0; l < ctx->dynlib_count; l++) {
		found = 0;
		for (k = 0; k < ctx->needed_count; k++) {
			if (strcmp(ctx->needed[k],
			    ctx->dynlibs[l].soname) == 0) {
				found = 1;
			}
		}
		if (!found) {
			if (ctx->needed_count >= LD_MAX_NEEDED) {
				return (ld_error(ctx, "too many shared "
				    "libraries"));
			}
			ctx->needed[ctx->needed_count++] =
			    ctx->dynlibs[l].soname;
		}
	}
	ld_dyn_sort(ctx);
	ctx->gnu_bloom = 1;
	while (ctx->gnu_bloom * 64 < ctx->gnu_buckets) {
		ctx->gnu_bloom <<= 1;
	}
	ctx->hash_buckets = 1;
	while (ctx->hash_buckets < (uint32_t)ctx->dynsym_count &&
	    ctx->hash_buckets < 4096) {
		ctx->hash_buckets <<= 1;
	}
	ctx->hash_size = 8 + 4 * (uint64_t)ctx->hash_buckets +
	    4 * (uint64_t)(ctx->dynsym_count + 1);
	ctx->gnu_hash_size = 16 + 8 * (uint64_t)ctx->gnu_bloom +
	    4 * (uint64_t)ctx->gnu_buckets + 4 * (uint64_t)ctx->dynsym_count;
	ctx->dynstr_size = 1;
	for (k = 0; k < ctx->dynsym_count; k++) {
		ctx->dynstr_size += strlen(ctx->dynsyms[k].name) + 1;
	}
	for (k = 0; k < ctx->needed_count; k++) {
		ctx->dynstr_size += strlen(ctx->needed[k]) + 1;
	}
	if (ctx->soname != NULL) {
		ctx->dynstr_size += strlen(ctx->soname) + 1;
	}
	if (ctx->runpath != NULL) {
		ctx->dynstr_size += strlen(ctx->runpath) + 1;
	}
	ctx->rela_dyn_count = 1 + absolute;
	ctx->rela_plt_count = 0;
	for (i = 0; i < (size_t)ctx->got_count; i++) {
		if (ctx->gots[i].import) {
			if (ctx->gots[i].plt_needed) {
				ctx->rela_plt_count++;
			}
		} else {
			ctx->rela_dyn_count++;
		}
	}
	ctx->plt_size = LD_DYN_PLT0 + 16 * (uint64_t)ctx->rela_plt_count;
	ctx->got_plt_size = 24 + 8 * (uint64_t)ctx->import_count;
	ctx->got_size = 8 * (uint64_t)(ctx->got_count - ctx->import_count);
	ctx->rela_dyn_size = (uint64_t)ctx->rela_dyn_count * 24;
	ctx->rela_plt_size = (uint64_t)ctx->rela_plt_count * 24;
	ctx->dynamic_size = (uint64_t)(ctx->needed_count + 20) * LD_DYN_SIZE;
	ctx->dynsym_size = (uint64_t)(ctx->dynsym_count + 1) * LD_DYNSYM_SIZE;
	return (0);
}

/* Whether `a` belongs after `b` in the table the gnu hash walks. */
static int
ld_dyn_before(const ld_dynsym *a, const ld_dynsym *b, uint32_t buckets)
{
	uint32_t	ba, bb;

	ba = a->hash % buckets;
	bb = b->hash % buckets;
	if (ba != bb) {
		return (ba > bb);
	}
	if (a->hash != b->hash) {
		return (a->hash > b->hash);
	}
	return (strcmp(a->name, b->name) > 0);
}

/*
 * The gnu hash table finds a symbol by its bucket and then walks the chain,
 * which is a run of neighbouring entries; the entries of one bucket therefore
 * have to stand together.  Everything but the null entry at index zero is
 * global in this table, so sorting by bucket is all it takes.
 */
static void
ld_dyn_sort(ld_context *ctx)
{
	ld_dynsym	tmp;
	uint32_t	buckets;
	int		i, j;

	buckets = 1;
	while (buckets < (uint32_t)ctx->dynsym_count && buckets < 4096) {
		buckets <<= 1;
	}
	ctx->gnu_buckets = buckets;
	ctx->gnu_symoffset = 1;
	for (i = 1; i < ctx->dynsym_count; i++) {
		tmp = ctx->dynsyms[i];
		j = i - 1;
		while (j >= 0 && ld_dyn_before(&ctx->dynsyms[j], &tmp,
		    buckets)) {
			ctx->dynsyms[j + 1] = ctx->dynsyms[j];
			j--;
		}
		ctx->dynsyms[j + 1] = tmp;
	}
}

/* The addresses of the exported symbols are only known after the layout. */
static int
ld_dyn_values(ld_context *ctx)
{
	ld_dynsym	*dyn;
	uint64_t	value;
	int		i;

	for (i = 0; i < ctx->dynsym_count; i++) {
		dyn = &ctx->dynsyms[i];
		if (dyn->import) {
			continue;
		}
		if (ld_resolve_symbol(ctx, dyn->obj, dyn->sym_index,
		    &value) != 0) {
			return (-1);
		}
		dyn->value = value;
	}
	return (0);
}

/*
 * The value a relocation against a symbol has to use.  A symbol this output
 * defines is direct; a symbol of a library is reached through its slot or,
 * when the reference is a call or a function address, through its stub.
 */
static int
ld_dyn_resolve(ld_context *ctx, ld_object *obj, uint32_t sym_index,
    uint32_t type, uint64_t *out)
{
	elf64_sym	*sym;
	const char	*name;
	int		dyn, got, want_got;

	if (!ctx->dynamic) {
		return (ld_resolve_symbol(ctx, obj, sym_index, out));
	}
	if (sym_index >= obj->sym_count) {
		return (ld_error(ctx, "%s: bad symbol index", obj->path));
	}
	sym = &obj->symtab[sym_index];
	name = obj->strtab + sym->st_name;
	want_got = (type == ELF64_R_X86_64_GOTPCREL ||
	    type == ELF64_R_X86_64_GOTPCRELX ||
	    type == ELF64_R_X86_64_REX_GOTPCRELX);
	if (sym->st_shndx != ELF64_SHN_UNDEF) {
		if (!want_got) {
			return (ld_resolve_symbol(ctx, obj, sym_index, out));
		}
		got = ld_got_find(ctx, name);
		if (got < 0) {
			return (ld_error(ctx, "%s: no slot for '%s'",
			    obj->path, name));
		}
		*out = ctx->gots[got].addr;
		return (0);
	}
	dyn = ld_dyn_find(ctx, name);
	if (dyn >= 0) {
		got = ctx->dynsyms[dyn].got;
		if (got < 0) {
			return (ld_error(ctx, "%s: no slot for '%s'",
			    obj->path, name));
		}
		if (want_got) {
			*out = ctx->gots[got].addr;
			return (0);
		}
		if (type == ELF64_R_X86_64_64) {
			return (ld_error(ctx, "%s: an absolute relocation "
			    "cannot name '%s', which is in a shared library",
			    obj->path, name));
		}
		if (type == ELF64_R_X86_64_PC32 &&
		    ctx->dynsyms[dyn].type != ELF64_STT_FUNC &&
		    ctx->dynsyms[dyn].type != ELF64_STT_NOTYPE) {
			return (ld_error(ctx, "%s: '%s' is data in a shared "
			    "library and a pc relative reference cannot reach "
			    "it, use the global offset table", obj->path,
			    name));
		}
		if (ctx->gots[got].plt == 0) {
			return (ld_error(ctx, "%s: no stub for '%s'",
			    obj->path, name));
		}
		*out = ctx->gots[got].plt;
		return (0);
	}
	if (ELF64_ST_BIND(sym->st_info) == ELF64_STB_WEAK) {
		*out = 0;
		return (0);
	}
	return (ld_error(ctx, "%s: undefined symbol '%s'", obj->path, name));
}

static int
ld_rela(emit_buf *buf, uint64_t offset, uint32_t type, uint32_t sym,
    int64_t addend)
{
	if (emit_buf_u64(buf, offset) != 0 ||
	    emit_buf_u64(buf, ELF64_R_INFO(sym, type)) != 0 ||
	    emit_buf_u64(buf, (uint64_t)addend) != 0) {
		return (-1);
	}
	return (0);
}

/*
 * A relocation that puts an address into a word of the output.  A dynamic
 * output cannot know the address while it is built, so the word is filled in by
 * the loader: for a symbol of this output that is a plain addition of the load
 * address, for a symbol a library may override - which is everything global in
 * a library - a relocation the loader resolves by name.
 */
static int
ld_dyn_absolute(ld_context *ctx, uint64_t place, const char *name,
    uint64_t value, int64_t addend)
{
	int	dyn;

	if (ctx->shared) {
		dyn = ld_dyn_find(ctx, name);
		if (dyn >= 0 && !ctx->dynsyms[dyn].import &&
		    !ctx->dynsyms[dyn].weak) {
			if (ld_rela(&ctx->rela_dyn, place,
			    ELF64_R_X86_64_64, (uint32_t)(dyn + 1),
			    addend) != 0) {
				return (ld_error(ctx, "out of memory"));
			}
			return (0);
		}
	}
	if (ld_rela(&ctx->rela_dyn, place, ELF64_R_X86_64_RELATIVE, 0,
	    (int64_t)(value + (uint64_t)addend)) != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	return (0);
}

/*
 * Where everything goes in a dynamic output.  The file starts at address zero
 * and every address equals its offset: the loader adds one base to all of them,
 * so there is nothing to gain from letting the two differ.  Every segment
 * starts on a page, and the code, the read only data and the writable data are
 * separate segments so that the pages can have the permissions they need.
 */
static void
ld_layout_dynamic(ld_context *ctx)
{
	uint64_t	off;

	off = sizeof(elf64_ehdr) + 7 * sizeof(elf64_phdr);
	if (ctx->interp.size != 0) {
		ctx->interp_vaddr = off;
		off += ctx->interp.size;
	}
	off = ld_align(off, 8);
	ctx->gnu_hash_vaddr = off;
	off += ctx->gnu_hash_size;
	off = ld_align(off, 8);
	ctx->hash_vaddr = off;
	off += ctx->hash_size;
	off = ld_align(off, 8);
	ctx->dynsym_vaddr = off;
	off += ctx->dynsym_size;
	ctx->dynstr_vaddr = off;
	off += ctx->dynstr_size;
	off = ld_align(off, 8);
	ctx->rela_dyn_vaddr = off;
	off += ctx->rela_dyn_size;
	off = ld_align(off, 8);
	ctx->rela_plt_vaddr = off;
	off += ctx->rela_plt_size;

	off = ld_align(off, 0x1000);
	ctx->plt_vaddr = off;
	off += ctx->plt_size;
	off = ld_align(off, 16);
	ctx->out_vaddr[LD_OUT_TEXT] = off;
	off += ctx->text.size;

	off = ld_align(off, 0x1000);
	ctx->out_vaddr[LD_OUT_RODATA] = off;
	off += ctx->rodata.size;

	off = ld_align(off, 0x1000);
	ctx->got_vaddr = off;
	off += ctx->got_plt_size + ctx->got_size;
	off = ld_align(off, 8);
	ctx->dynamic_vaddr = off;
	off += ctx->dynamic_size;
	off = ld_align(off, ctx->out_align[LD_OUT_DATA] ?
	    ctx->out_align[LD_OUT_DATA] : 8);
	ctx->out_vaddr[LD_OUT_DATA] = off;
	off += ctx->data.size;
	ctx->out_vaddr[LD_OUT_BSS] = ld_align(off,
	    ctx->out_align[LD_OUT_BSS] ? ctx->out_align[LD_OUT_BSS] : 8);
}

/*
 * The tables the loader reads: the symbol table, the two hash tables, the
 * stubs, the slots and the relocations that fill them.  The sizes were decided
 * before the layout, so the addresses are known here and everything can be
 * written once.
 */
static int
ld_dyn_tables(ld_context *ctx)
{
	ld_dynsym	*dyn;
	ld_got		*got;
	elf64_sym	entry;
	uint32_t	*buckets, *chains;
	uint64_t	*bloom;
	uint32_t	bucket, i, n, slot;
	uint64_t	plt;
	int		first, j;

	if (emit_buf_u8(&ctx->dynstr, 0) != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < (uint32_t)ctx->dynsym_count; i++) {
		dyn = &ctx->dynsyms[i];
		dyn->name_off = (uint32_t)ctx->dynstr.size;
		if (emit_buf_write(&ctx->dynstr, dyn->name,
		    strlen(dyn->name) + 1) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
	}
	for (i = 0; i < (uint32_t)ctx->needed_count; i++) {
		ctx->needed_off[i] = (uint32_t)ctx->dynstr.size;
		if (emit_buf_write(&ctx->dynstr, ctx->needed[i],
		    strlen(ctx->needed[i]) + 1) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
	}
	ctx->soname_off = 0;
	if (ctx->soname != NULL) {
		ctx->soname_off = (uint32_t)ctx->dynstr.size;
		if (emit_buf_write(&ctx->dynstr, ctx->soname,
		    strlen(ctx->soname) + 1) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
	}
	ctx->runpath_off = 0;
	if (ctx->runpath != NULL) {
		ctx->runpath_off = (uint32_t)ctx->dynstr.size;
		if (emit_buf_write(&ctx->dynstr, ctx->runpath,
		    strlen(ctx->runpath) + 1) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
	}
	if (ctx->dynstr.size != (size_t)ctx->dynstr_size) {
		return (ld_error(ctx, "internal: the string table changed "
		    "size"));
	}

	/*
	 * The slots: the first three belong to the loader, then the imported
	 * symbols, then the ones whose content this link knows.
	 */
	slot = 0;
	for (i = 0; i < (uint32_t)ctx->got_count; i++) {
		if (ctx->gots[i].import) {
			ctx->gots[i].addr = ctx->got_vaddr + 24 + 8 * slot;
			slot++;
		}
	}
	for (i = 0; i < (uint32_t)ctx->got_count; i++) {
		if (!ctx->gots[i].import) {
			ctx->gots[i].addr = ctx->got_vaddr + 24 + 8 * slot;
			slot++;
		}
	}
	/* The stubs, in the order of the symbol table. */
	plt = ctx->plt_vaddr;
	n = 0;
	for (i = 0; i < (uint32_t)ctx->dynsym_count; i++) {
		dyn = &ctx->dynsyms[i];
		if (!dyn->import) {
			continue;
		}
		if (dyn->got < 0 || dyn->got >= ctx->got_count) {
			return (ld_error(ctx, "internal: a symbol without a "
			    "slot"));
		}
		got = &ctx->gots[dyn->got];
		got->dyn = (int)(i + 1);
		if (!got->plt_needed) {
			continue;
		}
		n++;
		got->plt_index = n;
		got->plt = plt + 16 * (uint64_t)n;
	}
	if (n != (uint32_t)ctx->rela_plt_count) {
		return (ld_error(ctx, "internal: the stub count changed"));
	}

	/* The first stub is the one a lazy resolver would return to. */
	if (emit_buf_u8(&ctx->plt, 0xff) != 0 ||
	    emit_buf_u8(&ctx->plt, 0x35) != 0 ||
	    emit_buf_i32(&ctx->plt, (int32_t)((ctx->got_vaddr + 8) -
	    (plt + 6))) != 0 ||
	    emit_buf_u8(&ctx->plt, 0xff) != 0 ||
	    emit_buf_u8(&ctx->plt, 0x25) != 0 ||
	    emit_buf_i32(&ctx->plt, (int32_t)((ctx->got_vaddr + 16) -
	    (plt + 12))) != 0 ||
	    emit_buf_u8(&ctx->plt, 0x0f) != 0 ||
	    emit_buf_u8(&ctx->plt, 0x1f) != 0 ||
	    emit_buf_u8(&ctx->plt, 0x40) != 0 ||
	    emit_buf_u8(&ctx->plt, 0x00) != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < (uint32_t)ctx->got_count; i++) {
		uint64_t	base;

		got = &ctx->gots[i];
		if (!got->import || got->plt_index == 0) {
			continue;
		}
		base = got->plt;
		if (emit_buf_u8(&ctx->plt, 0xff) != 0 ||
		    emit_buf_u8(&ctx->plt, 0x25) != 0 ||
		    emit_buf_i32(&ctx->plt, (int32_t)(got->addr -
		    (base + 6))) != 0 ||
		    emit_buf_u8(&ctx->plt, 0x68) != 0 ||
		    emit_buf_u32(&ctx->plt, got->plt_index) != 0 ||
		    emit_buf_u8(&ctx->plt, 0xe9) != 0 ||
		    emit_buf_i32(&ctx->plt, (int32_t)(plt - (base + 16))) !=
		    0) {
			return (ld_error(ctx, "out of memory"));
		}
		if (ld_rela(&ctx->rela_plt, got->addr,
		    ELF64_R_X86_64_JUMP_SLOT, (uint32_t)got->dyn, 0) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
	}
	if (ctx->plt.size != (size_t)ctx->plt_size ||
	    ctx->rela_plt.size != (size_t)ctx->rela_plt_size) {
		return (ld_error(ctx, "internal: the stub tables changed "
		    "size"));
	}

	/* The content of the slots and what has to happen to it. */
	if (emit_buf_u64(&ctx->got, ctx->dynamic_vaddr) != 0 ||
	    emit_buf_u64(&ctx->got, 0) != 0 ||
	    emit_buf_u64(&ctx->got, 0) != 0 ||
	    ld_rela(&ctx->rela_dyn, ctx->got_vaddr,
	    ELF64_R_X86_64_RELATIVE, 0, (int64_t)ctx->dynamic_vaddr) != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < (uint32_t)ctx->got_count; i++) {
		got = &ctx->gots[i];
		if (got->import) {
			if (emit_buf_u64(&ctx->got, 0) != 0) {
				return (ld_error(ctx, "out of memory"));
			}
			continue;
		}
		j = ld_dyn_find(ctx, got->name);
		if (j < 0) {
			return (ld_error(ctx, "internal: a slot for '%s' "
			    "without a symbol", got->name));
		}
		if (emit_buf_u64(&ctx->got, ctx->dynsyms[j].value) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
		if (ctx->shared && !ctx->dynsyms[j].weak) {
			if (ld_rela(&ctx->rela_dyn, got->addr,
			    ELF64_R_X86_64_GLOB_DAT, (uint32_t)(j + 1),
			    0) != 0) {
				return (ld_error(ctx, "out of memory"));
			}
		} else if (ld_rela(&ctx->rela_dyn, got->addr,
		    ELF64_R_X86_64_RELATIVE, 0,
		    (int64_t)ctx->dynsyms[j].value) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
	}
	if (ctx->got.size !=
	    (size_t)(ctx->got_plt_size + ctx->got_size)) {
		return (ld_error(ctx, "internal: the offset table changed "
		    "size"));
	}

	/* The symbol table itself. */
	memset(&entry, 0, sizeof(entry));
	if (emit_buf_write(&ctx->dynsym_buf, &entry, sizeof(entry)) != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < (uint32_t)ctx->dynsym_count; i++) {
		dyn = &ctx->dynsyms[i];
		memset(&entry, 0, sizeof(entry));
		entry.st_name = dyn->name_off;
		entry.st_info = ELF64_ST_INFO(dyn->weak ?
		    ELF64_STB_WEAK : ELF64_STB_GLOBAL, dyn->type);
		entry.st_other = ELF64_STV_DEFAULT;
		if (dyn->import) {
			entry.st_shndx = ELF64_SHN_UNDEF;
			entry.st_value = 0;
		} else {
			/* A section index the loader adds the base to. */
			entry.st_shndx = 1;
			entry.st_value = dyn->value;
		}
		if (emit_buf_write(&ctx->dynsym_buf, &entry,
		    sizeof(entry)) != 0) {
			return (ld_error(ctx, "out of memory"));
		}
	}
	if (ctx->dynsym_buf.size != (size_t)ctx->dynsym_size) {
		return (ld_error(ctx, "internal: the symbol table changed "
		    "size"));
	}

	/* The hash tables. */
	buckets = calloc(ctx->hash_buckets, sizeof(*buckets));
	chains = calloc(ctx->dynsym_count + 1, sizeof(*chains));
	if (buckets == NULL || chains == NULL) {
		free(buckets);
		free(chains);
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < (uint32_t)ctx->dynsym_count; i++) {
		bucket = ld_elf_hash(ctx->dynsyms[i].name) %
		    ctx->hash_buckets;
		chains[i + 1] = buckets[bucket];
		buckets[bucket] = i + 1;
	}
	if (emit_buf_u32(&ctx->sysv_hash, ctx->hash_buckets) != 0 ||
	    emit_buf_u32(&ctx->sysv_hash,
	    (uint32_t)ctx->dynsym_count + 1) != 0) {
		free(buckets);
		free(chains);
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < ctx->hash_buckets; i++) {
		if (emit_buf_u32(&ctx->sysv_hash, buckets[i]) != 0) {
			free(buckets);
			free(chains);
			return (ld_error(ctx, "out of memory"));
		}
	}
	for (i = 0; i <= (uint32_t)ctx->dynsym_count; i++) {
		if (emit_buf_u32(&ctx->sysv_hash, chains[i]) != 0) {
			free(buckets);
			free(chains);
			return (ld_error(ctx, "out of memory"));
		}
	}
	free(buckets);
	free(chains);
	if (ctx->sysv_hash.size != (size_t)ctx->hash_size) {
		return (ld_error(ctx, "internal: the hash table changed "
		    "size"));
	}

	buckets = calloc(ctx->gnu_buckets, sizeof(*buckets));
	chains = calloc(ctx->dynsym_count + 1, sizeof(*chains));
	bloom = calloc(ctx->gnu_bloom, sizeof(*bloom));
	if (buckets == NULL || chains == NULL || bloom == NULL) {
		free(buckets);
		free(chains);
		free(bloom);
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < (uint32_t)ctx->dynsym_count; i++) {
		uint32_t	h;

		h = ctx->dynsyms[i].hash;
		bloom[(h / 64) % ctx->gnu_bloom] |= 1UL << (h % 64);
		bloom[(h / 64) % ctx->gnu_bloom] |=
		    1UL << ((h >> 6) % 64);
		bucket = h % ctx->gnu_buckets;
		if (buckets[bucket] == 0) {
			buckets[bucket] = i + 1;
		}
		chains[i] = h & ~1u;
		first = (i + 1 == (uint32_t)ctx->dynsym_count) ||
		    (ctx->dynsyms[i + 1].hash % ctx->gnu_buckets != bucket);
		if (first) {
			chains[i] |= 1;
		}
	}
	if (emit_buf_u32(&ctx->gnu_hash, ctx->gnu_buckets) != 0 ||
	    emit_buf_u32(&ctx->gnu_hash, ctx->gnu_symoffset) != 0 ||
	    emit_buf_u32(&ctx->gnu_hash, ctx->gnu_bloom) != 0 ||
	    emit_buf_u32(&ctx->gnu_hash, 6) != 0) {
		free(buckets);
		free(chains);
		free(bloom);
		return (ld_error(ctx, "out of memory"));
	}
	for (i = 0; i < ctx->gnu_bloom; i++) {
		if (emit_buf_u64(&ctx->gnu_hash, bloom[i]) != 0) {
			free(buckets);
			free(chains);
			free(bloom);
			return (ld_error(ctx, "out of memory"));
		}
	}
	for (i = 0; i < ctx->gnu_buckets; i++) {
		if (emit_buf_u32(&ctx->gnu_hash, buckets[i]) != 0) {
			free(buckets);
			free(chains);
			free(bloom);
			return (ld_error(ctx, "out of memory"));
		}
	}
	for (i = 0; i < (uint32_t)ctx->dynsym_count; i++) {
		if (emit_buf_u32(&ctx->gnu_hash, chains[i]) != 0) {
			free(buckets);
			free(chains);
			free(bloom);
			return (ld_error(ctx, "out of memory"));
		}
	}
	free(buckets);
	free(chains);
	free(bloom);
	if (ctx->gnu_hash.size != (size_t)ctx->gnu_hash_size) {
		return (ld_error(ctx, "internal: the gnu hash table changed "
		    "size"));
	}
	return (0);
}

/* The dynamic section: every address the loader needs, and nothing else. */
static int
ld_dyn_dynamic(ld_context *ctx)
{
	int	i;
	int	rc;

	rc = 0;
	for (i = 0; i < ctx->needed_count && rc == 0; i++) {
		rc = emit_buf_u64(&ctx->dyn_sec, ELF64_DT_NEEDED) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec,
		    ctx->needed_off[i]) != 0;
	}
	if (rc == 0 && ctx->soname != NULL) {
		rc = emit_buf_u64(&ctx->dyn_sec, ELF64_DT_SONAME) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->soname_off) != 0;
	}
	if (rc == 0 && ctx->runpath != NULL) {
		rc = emit_buf_u64(&ctx->dyn_sec, ELF64_DT_RUNPATH) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->runpath_off) != 0;
	}
	if (rc == 0) {
		rc = emit_buf_u64(&ctx->dyn_sec, ELF64_DT_GNU_HASH) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->gnu_hash_vaddr) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_HASH) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->hash_vaddr) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_STRTAB) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->dynstr_vaddr) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_STRSZ) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->dynstr.size) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_SYMTAB) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->dynsym_vaddr) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_SYMENT) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, sizeof(elf64_sym)) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_RELA) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->rela_dyn_vaddr) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_RELASZ) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->rela_dyn.size) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_RELAENT) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, sizeof(elf64_rela)) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_JMPREL) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->rela_plt_vaddr) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_PLTRELSZ) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->rela_plt.size) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_PLTREL) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_RELA) != 0;
	}
	if (rc == 0) {
		rc = emit_buf_u64(&ctx->dyn_sec, ELF64_DT_PLTGOT) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ctx->got_vaddr) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DT_FLAGS) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DF_BIND_NOW) != 0;
	}
	if (rc == 0 && !ctx->shared) {
		rc = emit_buf_u64(&ctx->dyn_sec, ELF64_DT_FLAGS_1) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, ELF64_DF_1_PIE) != 0;
	}
	if (rc == 0) {
		rc = emit_buf_u64(&ctx->dyn_sec, ELF64_DT_NULL) != 0 ||
		    emit_buf_u64(&ctx->dyn_sec, 0) != 0;
	}
	if (rc != 0) {
		return (ld_error(ctx, "out of memory"));
	}
	if (ctx->dyn_sec.size > (size_t)ctx->dynamic_size) {
		return (ld_error(ctx, "internal: the dynamic section grew"));
	}
	ctx->dynamic_size = ctx->dyn_sec.size;
	return (0);
}

/* Fills the file with zeroes up to an offset, where the next part goes. */
static int
ld_pad(FILE *fp, uint64_t target)
{
	long	here;

	here = ftell(fp);
	while (here >= 0 && (uint64_t)here < target) {
		if (fputc(0, fp) == EOF) {
			return (-1);
		}
		here++;
	}
	return (here < 0 ? -1 : 0);
}

/*
 * The dynamic output: a program the loader starts, or a library it maps.  The
 * section headers are written too, because a tool that looks at the file - and
 * the loader of this system - expects to find the tables named there.
 */
static int
ld_write_dynamic_output(ld_context *ctx, uint64_t entry)
{
	static const char *const names[] = {
		"", ".interp", ".gnu.hash", ".hash", ".dynsym", ".dynstr",
		".rela.dyn", ".rela.plt", ".plt", ".text", ".rodata",
		".got.plt", ".got", ".dynamic", ".data", ".bss",
		".shstrtab"
	};
	struct {
		uint32_t	name;
		uint32_t	type;
		uint64_t	flags;
		uint64_t	addr;
		uint64_t	off;
		uint64_t	size;
		uint32_t	link;
		uint32_t	info;
		uint64_t	align;
		uint64_t	entsize;
	} sec[17];
	struct {
		int			index;
		const emit_buf		*buf;
	} parts[] = {
		{ 1, &ctx->interp }, { 2, &ctx->gnu_hash },
		{ 3, &ctx->sysv_hash }, { 4, &ctx->dynsym_buf },
		{ 5, &ctx->dynstr }, { 6, &ctx->rela_dyn },
		{ 7, &ctx->rela_plt }, { 8, &ctx->plt }, { 9, &ctx->text },
		{ 10, &ctx->rodata }, { 11, &ctx->got }, { 13, &ctx->dyn_sec },
		{ 14, &ctx->data }
	};
	elf64_ehdr	ehdr;
	elf64_phdr	phdrs[7];
	char		shstr[256];
	size_t		shstr_len, len;
	uint64_t	shoff, text_end, data_end, ro_v, table_end;
	uint16_t	phnum, shnum;
	FILE		*fp;
	int		i, rc;

	memset(sec, 0, sizeof(sec));
	memset(shstr, 0, sizeof(shstr));
	shstr_len = 1;
	shstr[0] = '\0';
	for (i = 1; i < 17; i++) {
		len = strlen(names[i]) + 1;
		if (shstr_len + len > sizeof(shstr)) {
			return (ld_error(ctx, "internal: too many section "
			    "names"));
		}
		memcpy(shstr + shstr_len, names[i], len);
		sec[i].name = (uint32_t)shstr_len;
		shstr_len += len;
	}
	sec[1].type = ELF64_SHT_PROGBITS;
	sec[1].flags = ELF64_SHF_ALLOC;
	sec[1].addr = ctx->interp_vaddr;
	sec[1].off = ctx->interp_vaddr;
	sec[1].size = ctx->interp.size;
	sec[1].align = 1;
	sec[2].type = ELF64_SHT_GNU_HASH;
	sec[2].flags = ELF64_SHF_ALLOC;
	sec[2].addr = ctx->gnu_hash_vaddr;
	sec[2].off = ctx->gnu_hash_vaddr;
	sec[2].size = ctx->gnu_hash.size;
	sec[2].link = 4;
	sec[2].align = 8;
	sec[3].type = ELF64_SHT_HASH;
	sec[3].flags = ELF64_SHF_ALLOC;
	sec[3].addr = ctx->hash_vaddr;
	sec[3].off = ctx->hash_vaddr;
	sec[3].size = ctx->sysv_hash.size;
	sec[3].link = 4;
	sec[3].align = 8;
	sec[3].entsize = 4;
	sec[4].type = ELF64_SHT_DYNSYM;
	sec[4].flags = ELF64_SHF_ALLOC;
	sec[4].addr = ctx->dynsym_vaddr;
	sec[4].off = ctx->dynsym_vaddr;
	sec[4].size = ctx->dynsym_buf.size;
	sec[4].link = 5;
	sec[4].info = 1;
	sec[4].align = 8;
	sec[4].entsize = sizeof(elf64_sym);
	sec[5].type = ELF64_SHT_STRTAB;
	sec[5].flags = ELF64_SHF_ALLOC;
	sec[5].addr = ctx->dynstr_vaddr;
	sec[5].off = ctx->dynstr_vaddr;
	sec[5].size = ctx->dynstr.size;
	sec[5].align = 1;
	sec[6].type = ELF64_SHT_RELA;
	sec[6].flags = ELF64_SHF_ALLOC;
	sec[6].addr = ctx->rela_dyn_vaddr;
	sec[6].off = ctx->rela_dyn_vaddr;
	sec[6].size = ctx->rela_dyn.size;
	sec[6].link = 4;
	sec[6].align = 8;
	sec[6].entsize = sizeof(elf64_rela);
	sec[7].type = ELF64_SHT_RELA;
	sec[7].flags = ELF64_SHF_ALLOC;
	sec[7].addr = ctx->rela_plt_vaddr;
	sec[7].off = ctx->rela_plt_vaddr;
	sec[7].size = ctx->rela_plt.size;
	sec[7].link = 4;
	sec[7].align = 8;
	sec[7].entsize = sizeof(elf64_rela);
	sec[8].type = ELF64_SHT_PROGBITS;
	sec[8].flags = ELF64_SHF_ALLOC | ELF64_SHF_EXECINSTR;
	sec[8].addr = ctx->plt_vaddr;
	sec[8].off = ctx->plt_vaddr;
	sec[8].size = ctx->plt.size;
	sec[8].align = 16;
	sec[9].type = ELF64_SHT_PROGBITS;
	sec[9].flags = ELF64_SHF_ALLOC | ELF64_SHF_EXECINSTR;
	sec[9].addr = ctx->out_vaddr[LD_OUT_TEXT];
	sec[9].off = ctx->out_vaddr[LD_OUT_TEXT];
	sec[9].size = ctx->text.size;
	sec[9].align = 16;
	sec[10].type = ELF64_SHT_PROGBITS;
	sec[10].flags = ELF64_SHF_ALLOC;
	sec[10].addr = ctx->out_vaddr[LD_OUT_RODATA];
	sec[10].off = ctx->out_vaddr[LD_OUT_RODATA];
	sec[10].size = ctx->rodata.size;
	sec[10].align = 8;
	sec[11].type = ELF64_SHT_PROGBITS;
	sec[11].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sec[11].addr = ctx->got_vaddr;
	sec[11].off = ctx->got_vaddr;
	sec[11].size = ctx->got_plt_size;
	sec[11].align = 8;
	sec[12].type = ELF64_SHT_PROGBITS;
	sec[12].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sec[12].addr = ctx->got_vaddr + ctx->got_plt_size;
	sec[12].off = ctx->got_vaddr + ctx->got_plt_size;
	sec[12].size = ctx->got_size;
	sec[12].align = 8;
	sec[13].type = ELF64_SHT_DYNAMIC;
	sec[13].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sec[13].addr = ctx->dynamic_vaddr;
	sec[13].off = ctx->dynamic_vaddr;
	sec[13].size = ctx->dyn_sec.size;
	sec[13].link = 5;
	sec[13].align = 8;
	sec[13].entsize = LD_DYN_SIZE;
	sec[14].type = ELF64_SHT_PROGBITS;
	sec[14].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sec[14].addr = ctx->out_vaddr[LD_OUT_DATA];
	sec[14].off = ctx->out_vaddr[LD_OUT_DATA];
	sec[14].size = ctx->data.size;
	sec[14].align = 8;
	sec[15].type = ELF64_SHT_NOBITS;
	sec[15].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sec[15].addr = ctx->out_vaddr[LD_OUT_BSS];
	sec[15].size = ctx->bss_size;
	sec[15].align = 8;

	text_end = ctx->out_vaddr[LD_OUT_TEXT] + ctx->text.size;
	ro_v = ctx->out_vaddr[LD_OUT_RODATA];
	data_end = ctx->out_vaddr[LD_OUT_DATA] + ctx->data.size;
	sec[15].off = data_end;
	shoff = ld_align(data_end, 8);
	shnum = 17;
	sec[16].type = ELF64_SHT_STRTAB;
	sec[16].off = shoff + shnum * sizeof(sec[0]);
	sec[16].size = shstr_len;
	sec[16].align = 1;

	memset(phdrs, 0, sizeof(phdrs));
	phnum = 0;
	phdrs[phnum].p_type = ELF64_PT_PHDR;
	phdrs[phnum].p_flags = ELF64_PF_R;
	phdrs[phnum].p_offset = sizeof(elf64_ehdr);
	phdrs[phnum].p_vaddr = sizeof(elf64_ehdr);
	phdrs[phnum].p_paddr = sizeof(elf64_ehdr);
	phdrs[phnum].p_align = 8;
	phnum++;
	if (ctx->interp.size != 0) {
		phdrs[phnum].p_type = ELF64_PT_INTERP;
		phdrs[phnum].p_flags = ELF64_PF_R;
		phdrs[phnum].p_offset = ctx->interp_vaddr;
		phdrs[phnum].p_vaddr = ctx->interp_vaddr;
		phdrs[phnum].p_paddr = ctx->interp_vaddr;
		phdrs[phnum].p_filesz = ctx->interp.size;
		phdrs[phnum].p_memsz = ctx->interp.size;
		phdrs[phnum].p_align = 1;
		phnum++;
	}
	table_end = ctx->rela_plt_vaddr + ctx->rela_plt.size;
	phdrs[phnum].p_type = ELF64_PT_LOAD;
	phdrs[phnum].p_flags = ELF64_PF_R;
	phdrs[phnum].p_offset = 0;
	phdrs[phnum].p_vaddr = 0;
	phdrs[phnum].p_paddr = 0;
	phdrs[phnum].p_filesz = table_end;
	phdrs[phnum].p_memsz = table_end;
	phdrs[phnum].p_align = 0x1000;
	phnum++;
	phdrs[phnum].p_type = ELF64_PT_LOAD;
	phdrs[phnum].p_flags = ELF64_PF_R | ELF64_PF_X;
	phdrs[phnum].p_offset = ctx->plt_vaddr;
	phdrs[phnum].p_vaddr = ctx->plt_vaddr;
	phdrs[phnum].p_paddr = ctx->plt_vaddr;
	phdrs[phnum].p_filesz = text_end - ctx->plt_vaddr;
	phdrs[phnum].p_memsz = text_end - ctx->plt_vaddr;
	phdrs[phnum].p_align = 0x1000;
	phnum++;
	phdrs[phnum].p_type = ELF64_PT_LOAD;
	phdrs[phnum].p_flags = ELF64_PF_R;
	phdrs[phnum].p_offset = ro_v;
	phdrs[phnum].p_vaddr = ro_v;
	phdrs[phnum].p_paddr = ro_v;
	phdrs[phnum].p_filesz = ctx->rodata.size;
	phdrs[phnum].p_memsz = ctx->rodata.size;
	phdrs[phnum].p_align = 0x1000;
	phnum++;
	phdrs[phnum].p_type = ELF64_PT_LOAD;
	phdrs[phnum].p_flags = ELF64_PF_R | ELF64_PF_W;
	phdrs[phnum].p_offset = ctx->got_vaddr;
	phdrs[phnum].p_vaddr = ctx->got_vaddr;
	phdrs[phnum].p_paddr = ctx->got_vaddr;
	phdrs[phnum].p_filesz = data_end - ctx->got_vaddr;
	phdrs[phnum].p_memsz = data_end - ctx->got_vaddr + ctx->bss_size;
	phdrs[phnum].p_align = 0x1000;
	phnum++;
	phdrs[phnum].p_type = ELF64_PT_DYNAMIC;
	phdrs[phnum].p_flags = ELF64_PF_R | ELF64_PF_W;
	phdrs[phnum].p_offset = ctx->dynamic_vaddr;
	phdrs[phnum].p_vaddr = ctx->dynamic_vaddr;
	phdrs[phnum].p_paddr = ctx->dynamic_vaddr;
	phdrs[phnum].p_filesz = ctx->dyn_sec.size;
	phdrs[phnum].p_memsz = ctx->dyn_sec.size;
	phdrs[phnum].p_align = 8;
	phnum++;
	phdrs[0].p_filesz = (uint64_t)phnum * sizeof(elf64_phdr);
	phdrs[0].p_memsz = phdrs[0].p_filesz;

	memset(&ehdr, 0, sizeof(ehdr));
	ehdr.e_ident[0] = 0x7f;
	ehdr.e_ident[1] = 'E';
	ehdr.e_ident[2] = 'L';
	ehdr.e_ident[3] = 'F';
	ehdr.e_ident[4] = ELF64_ELFCLASS64;
	ehdr.e_ident[5] = ELF64_ELFDATA2LSB;
	ehdr.e_ident[6] = ELF64_EV_CURRENT;
	ehdr.e_ident[7] = ELF64_ELFOSABI_SYSV;
	ehdr.e_type = ELF64_ET_DYN;
	ehdr.e_machine = ELF64_EM_X86_64;
	ehdr.e_version = ELF64_EV_CURRENT;
	ehdr.e_entry = entry;
	ehdr.e_phoff = sizeof(elf64_ehdr);
	ehdr.e_shoff = shoff;
	ehdr.e_ehsize = sizeof(elf64_ehdr);
	ehdr.e_phentsize = sizeof(elf64_phdr);
	ehdr.e_phnum = phnum;
	ehdr.e_shentsize = sizeof(elf64_shdr);
	ehdr.e_shnum = shnum;
	ehdr.e_shstrndx = 16;

	fp = fopen(ctx->output, "wb");
	if (fp == NULL) {
		return (ld_error(ctx, "cannot write %s", ctx->output));
	}
	rc = 0;
	if (fwrite(&ehdr, 1, sizeof(ehdr), fp) != sizeof(ehdr) ||
	    fwrite(phdrs, 1, sizeof(elf64_phdr) * phnum, fp) !=
	    (size_t)(sizeof(elf64_phdr) * phnum)) {
		rc = -1;
	}
	for (i = 0; rc == 0 &&
	    i < (int)(sizeof(parts) / sizeof(parts[0])); i++) {
		if (parts[i].buf->size == 0) {
			continue;
		}
		if (ld_pad(fp, sec[parts[i].index].off) != 0 ||
		    fwrite(parts[i].buf->data, 1, parts[i].buf->size, fp) !=
		    parts[i].buf->size) {
			rc = -1;
		}
	}
	if (rc == 0 && (ld_pad(fp, shoff) != 0 ||
	    fwrite(sec, 1, sizeof(sec), fp) != sizeof(sec) ||
	    fwrite(shstr, 1, shstr_len, fp) != shstr_len)) {
		rc = -1;
	}
	if (fclose(fp) != 0) {
		rc = -1;
	}
#if LD_HAVE_CHMOD
	if (rc == 0 && chmod(ctx->output, 0755) != 0) {
		rc = -1;
	}
#endif
	if (rc != 0) {
		return (ld_error(ctx, "cannot write %s", ctx->output));
	}
	return (0);
}

/* A map of where everything was put, which is what a size problem needs. */
static int
ld_write_map(ld_context *ctx, uint64_t entry)
{
	FILE	*fp;
	int	i;

	if (ctx->map_file == NULL) {
		return (0);
	}
	fp = fopen(ctx->map_file, "w");
	if (fp == NULL) {
		return (ld_error(ctx, "cannot write %s", ctx->map_file));
	}
	fprintf(fp, "entry 0x%llx\\n", (unsigned long long)entry);
	fprintf(fp, "%-12s %10s %10s %10s\\n", "section", "address", "size",
	    "align");
	fprintf(fp, "%-12s 0x%08llx %10llu %10llu\\n", ".text",
	    (unsigned long long)ctx->out_vaddr[LD_OUT_TEXT],
	    (unsigned long long)ctx->text.size,
	    (unsigned long long)ctx->out_align[LD_OUT_TEXT]);
	fprintf(fp, "%-12s 0x%08llx %10llu %10llu\\n", ".rodata",
	    (unsigned long long)ctx->out_vaddr[LD_OUT_RODATA],
	    (unsigned long long)ctx->rodata.size,
	    (unsigned long long)ctx->out_align[LD_OUT_RODATA]);
	fprintf(fp, "%-12s 0x%08llx %10llu %10llu\\n", ".data",
	    (unsigned long long)ctx->out_vaddr[LD_OUT_DATA],
	    (unsigned long long)ctx->data.size,
	    (unsigned long long)ctx->out_align[LD_OUT_DATA]);
	fprintf(fp, "%-12s 0x%08llx %10llu %10llu\\n", ".bss",
	    (unsigned long long)ctx->out_vaddr[LD_OUT_BSS],
	    (unsigned long long)ctx->bss_size,
	    (unsigned long long)ctx->out_align[LD_OUT_BSS]);
	fprintf(fp, "\\nsymbols\\n");
	for (i = 0; i < ctx->global_count; i++) {
		fprintf(fp, "0x%08llx %s\\n",
		    (unsigned long long)ctx->globals[i].value,
		    ctx->globals[i].name);
	}
	fclose(fp);
	return (0);
}

/*
 * -r: merge the inputs into a single relocatable object.
 *
 * The sections are concatenated exactly as they would be for an executable, but
 * the addresses are not decided and the relocations are written out again with
 * their symbol and section references adjusted to the merged tables.  This is
 * what turns a pile of objects from a compiler into one object to link later.
 */
static int
ld_write_relocatable_output(ld_context *ctx)
{
	elf64_section_desc	sections[4];
	elf64_symbol_desc	*symbols;
	elf64_rela_desc		*relocs;
	elf64_object_desc	desc;
	uint32_t		*map;
	size_t			sym_cap, rel_cap, sym_count, rel_count;
	int			i, j;

	sym_cap = 64;
	rel_cap = 64;
	for (j = 0; j < ctx->object_count; j++) {
		sym_cap += ctx->objects[j].sym_count;
		for (i = 1; i < ctx->objects[j].ehdr->e_shnum; i++) {
			if (ctx->objects[j].shdrs[i].sh_type ==
			    ELF64_SHT_RELA) {
				rel_cap += ctx->objects[j].shdrs[i].sh_size /
				    sizeof(elf64_rela);
			}
		}
	}
	map = calloc(sym_cap, sizeof(*map));
	symbols = calloc(sym_cap, sizeof(*symbols));
	relocs = calloc(rel_cap, sizeof(*relocs));
	if (map == NULL || symbols == NULL || relocs == NULL) {
		free(map);
		free(symbols);
		free(relocs);
		return (ld_error(ctx, "out of memory"));
	}
	sym_count = 0;
	rel_count = 0;
	for (j = 0; j < ctx->object_count; j++) {
		ld_object	*obj = &ctx->objects[j];
		uint32_t	*obj_map;
		size_t		k;

		obj_map = calloc(obj->sym_count ? obj->sym_count : 1,
		    sizeof(*obj_map));
		if (obj_map == NULL) {
			free(map);
			free(symbols);
			free(relocs);
			return (ld_error(ctx, "out of memory"));
		}
		obj->sym_map = obj_map;
		for (k = 1; k < obj->sym_count; k++) {
			elf64_sym	*sym = &obj->symtab[k];
			uint16_t	kind;

			if (ELF64_ST_TYPE(sym->st_info) ==
			    ELF64_STT_SECTION) {
				continue;
			}
			symbols[sym_count].name = obj->strtab +
			    sym->st_name;
			symbols[sym_count].bind =
			    ELF64_ST_BIND(sym->st_info);
			symbols[sym_count].type =
			    ELF64_ST_TYPE(sym->st_info);
			symbols[sym_count].size = sym->st_size;
			if (sym->st_shndx == ELF64_SHN_UNDEF) {
				symbols[sym_count].section = ELF64_SHN_UNDEF;
				symbols[sym_count].value = 0;
			} else if (sym->st_shndx == ELF64_SHN_COMMON) {
				int	g = ld_find_global(ctx,
				    obj->strtab + sym->st_name);

				symbols[sym_count].section = LD_OUT_BSS;
				symbols[sym_count].value = g >= 0 ?
				    ctx->globals[g].value : 0;
			} else if (sym->st_shndx == ELF64_SHN_ABS) {
				symbols[sym_count].section = ELF64_SHN_ABS;
				symbols[sym_count].value = sym->st_value;
			} else {
				kind = obj->section_kind[sym->st_shndx];
				if (kind == LD_OUT_NONE) {
					symbols[sym_count].section =
					    ELF64_SHN_UNDEF;
					symbols[sym_count].value = 0;
				} else {
					symbols[sym_count].section = kind;
					symbols[sym_count].value =
					    obj->section_off[sym->st_shndx] +
					    sym->st_value;
				}
			}
			obj_map[k] = (uint32_t)sym_count;
			sym_count++;
		}
	}
	for (j = 0; j < ctx->object_count; j++) {
		ld_object	*obj = &ctx->objects[j];

		for (i = 1; i < obj->ehdr->e_shnum; i++) {
			elf64_shdr	*shdr = &obj->shdrs[i];
			elf64_rela	*rela;
			uint16_t	kind;
			size_t		count, k;

			if (shdr->sh_type != ELF64_SHT_RELA ||
			    shdr->sh_info >= obj->ehdr->e_shnum) {
				continue;
			}
			kind = obj->section_kind[shdr->sh_info];
			if (kind == LD_OUT_NONE) {
				continue;
			}
			rela = (elf64_rela *)(obj->data + shdr->sh_offset);
			count = shdr->sh_size / sizeof(elf64_rela);
			for (k = 0; k < count && rel_count < rel_cap; k++) {
				uint32_t	sym;

				sym = ELF64_R_SYM(rela[k].r_info);
				if (sym >= obj->sym_count ||
				    obj->sym_map[sym] == 0) {
					if (sym == 0) {
						continue;
					}
					continue;
				}
				relocs[rel_count].section = kind;
				relocs[rel_count].offset =
				    obj->section_off[shdr->sh_info] +
				    rela[k].r_offset;
				relocs[rel_count].type =
				    ELF64_R_TYPE(rela[k].r_info);
				relocs[rel_count].symbol = obj->sym_map[sym];
				relocs[rel_count].addend = rela[k].r_addend;
				rel_count++;
			}
		}
	}
	memset(sections, 0, sizeof(sections));
	sections[0].name = ".text";
	sections[0].type = ELF64_SHT_PROGBITS;
	sections[0].flags = ELF64_SHF_ALLOC | ELF64_SHF_EXECINSTR;
	sections[0].align = ctx->out_align[LD_OUT_TEXT];
	sections[0].data = ctx->text.data;
	sections[0].size = ctx->text.size;
	sections[1].name = ".rodata";
	sections[1].type = ELF64_SHT_PROGBITS;
	sections[1].flags = ELF64_SHF_ALLOC;
	sections[1].align = ctx->out_align[LD_OUT_RODATA];
	sections[1].data = ctx->rodata.data;
	sections[1].size = ctx->rodata.size;
	sections[2].name = ".data";
	sections[2].type = ELF64_SHT_PROGBITS;
	sections[2].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sections[2].align = ctx->out_align[LD_OUT_DATA];
	sections[2].data = ctx->data.data;
	sections[2].size = ctx->data.size;
	sections[3].name = ".bss";
	sections[3].type = ELF64_SHT_NOBITS;
	sections[3].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sections[3].align = ctx->out_align[LD_OUT_BSS];
	sections[3].size = ctx->bss_size;
	memset(&desc, 0, sizeof(desc));
	desc.sections = sections;
	desc.section_count = 4;
	desc.symbols = symbols;
	desc.symbol_count = sym_count;
	desc.relocs = relocs;
	desc.reloc_count = rel_count;
	i = elf64_write_relocatable(ctx->output, &desc);
	free(map);
	free(symbols);
	free(relocs);
	if (i != 0) {
		return (ld_error(ctx, "cannot write %s", ctx->output));
	}
	return (0);
}


/* --defsym name=value: an absolute symbol the objects were never told about. */
static int
ld_add_defsyms(ld_context *ctx)
{
	ld_global	*global;
	char		*name, *eq;
	int64_t		value;
	int		i;

	for (i = 0; i < ctx->defsym_count; i++) {
		name = ctx->defsyms[i];
		eq = strchr(name, '=');
		if (eq == NULL) {
			return (ld_error(ctx, "--defsym needs name=value"));
		}
		*eq = '\0';
		value = (int64_t)strtoul(eq + 1, NULL, 0);
		if (ld_find_global(ctx, name) >= 0) {
			return (ld_error(ctx, "cannot --defsym '%s': it is "
			    "already defined", name));
		}
		if (ctx->global_count >= LD_MAX_GLOBALS) {
			return (ld_error(ctx, "too many global symbols"));
		}
		global = &ctx->globals[ctx->global_count++];
		memset(global, 0, sizeof(*global));
		global->name = name;
		global->value = (uint64_t)value;
	}
	return (0);
}

static void
ld_usage(void)
{
	fprintf(stderr,
	    "usage: ld [options] file.o|lib.a|lib.so ...\n"
	    "  -o file          write the program to file\n"
	    "  -e symbol        entry point (default _start)\n"
	    "  -r               merge the inputs into one object\n"
	    "  -pie             build a position independent program that\n"
	    "                   uses shared libraries\n"
	    "  -shared          build a shared library instead of a program\n"
	    "  -static          never take a shared library\n"
	    "  -dynamic-linker path  the loader that starts the program\n"
	    "                   (default " LD_DEFAULT_INTERP ")\n"
	    "  -soname name     the name a shared library is loaded by\n"
	    "  -rpath dir       where the loader looks for the libraries\n"
	    "  --export-dynamic export every global symbol\n"
	    "  -Ttext addr      where the code is placed\n"
	    "  -Tdata addr      where the data is placed\n"
	    "  -Tbss addr       where the bss is placed\n"
	    "  -Map file        write a map of the addresses\n"
	    "  -L dir           search dir for libraries\n"
	    "  -l name          link libname.so or libname.a from -L\n"
	    "  -u symbol        pull in the archive member that defines it\n"
	    "  --defsym n=v     define an absolute symbol\n"
	    "  -native[=sym]    build a native binary with an API trampoline\n");
}

static int
ld_arg_looks_archive(const char *arg)
{
	size_t	len;

	if (!arg) {
		return (0);
	}
	len = strlen(arg);
	return (len >= 2 && strcmp(arg + len - 2, ".a") == 0);
}

int
main(int argc, char **argv, char **envp)
{
	ld_context	ctx;
	char		*end;
	int		i;

	(void)envp;
	ld_init(&ctx);
	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
			ctx.output = argv[++i];
		} else if (strcmp(argv[i], "-e") == 0 && i + 1 < argc) {
			ctx.entry_name = argv[++i];
		} else if (strcmp(argv[i], "-r") == 0 ||
		    strcmp(argv[i], "--relocatable") == 0) {
			ctx.relocatable = 1;
		} else if (strcmp(argv[i], "-pie") == 0 ||
		    strcmp(argv[i], "--pie") == 0) {
			ctx.dynamic = 1;
		} else if (strcmp(argv[i], "-shared") == 0 ||
		    strcmp(argv[i], "--shared") == 0) {
			ctx.dynamic = 1;
			ctx.shared = 1;
		} else if (strcmp(argv[i], "-static") == 0) {
			ctx.static_link = 1;
		} else if (strcmp(argv[i], "--export-dynamic") == 0 ||
		    strcmp(argv[i], "-E") == 0) {
			/* Every global symbol of a dynamic output is exported. */
		} else if ((strcmp(argv[i], "-dynamic-linker") == 0 ||
		    strcmp(argv[i], "-interpreter") == 0) && i + 1 < argc) {
			ctx.dynamic_linker = argv[++i];
		} else if ((strcmp(argv[i], "-soname") == 0 ||
		    strcmp(argv[i], "--soname") == 0) && i + 1 < argc) {
			ctx.soname = argv[++i];
		} else if ((strcmp(argv[i], "-rpath") == 0 ||
		    strcmp(argv[i], "-R") == 0) && i + 1 < argc) {
			ctx.runpath = argv[++i];
		} else if (strcmp(argv[i], "-Map") == 0 && i + 1 < argc) {
			ctx.map_file = argv[++i];
		} else if (strcmp(argv[i], "-L") == 0 && i + 1 < argc) {
			if (ctx.lib_path_count >= LD_MAX_LIB_PATHS) {
				return (ld_error(&ctx, "too many -L options") != 0);
			}
			ctx.lib_paths[ctx.lib_path_count++] = argv[++i];
		} else if (strncmp(argv[i], "-l", 2) == 0) {
			char	lib_path[512];
			const char *name;
			int	is_shared;

			name = argv[i][2] != '\0' ? argv[i] + 2 :
			    (i + 1 < argc ? argv[++i] : NULL);
			if (name == NULL) {
				ld_usage();
				ld_free(&ctx);
				return (1);
			}
			if (ld_find_library(&ctx, name, lib_path,
			    sizeof(lib_path), &is_shared) != 0) {
				ld_free(&ctx);
				return (1);
			}
			if (is_shared) {
				ctx.dynamic = 1;
				if (ld_load_dynlib(&ctx,
				    strdup(lib_path)) != 0) {
					ld_free(&ctx);
					return (1);
				}
			} else if (ld_open_archive(&ctx,
			    strdup(lib_path)) != 0) {
				ld_free(&ctx);
				return (1);
			}
		} else if (strcmp(argv[i], "-u") == 0 && i + 1 < argc) {
			if (ctx.undef_count >= LD_MAX_LIB_PATHS) {
				ld_usage();
				ld_free(&ctx);
				return (1);
			}
			ctx.undef_names[ctx.undef_count++] = argv[++i];
		} else if (strcmp(argv[i], "--defsym") == 0 && i + 1 < argc) {
			if (ctx.defsym_count >= LD_MAX_LIB_PATHS) {
				ld_usage();
				ld_free(&ctx);
				return (1);
			}
			ctx.defsyms[ctx.defsym_count++] = argv[++i];
		} else if (strcmp(argv[i], "-Tdata") == 0 && i + 1 < argc) {
			ctx.data_vaddr = strtoul(argv[++i], &end, 0);
			if (*end != '\0') {
				ld_usage();
				ld_free(&ctx);
				return (1);
			}
		} else if (strcmp(argv[i], "-Tbss") == 0 && i + 1 < argc) {
			ctx.bss_vaddr = strtoul(argv[++i], &end, 0);
			if (*end != '\0') {
				ld_usage();
				ld_free(&ctx);
				return (1);
			}
		} else if (strcmp(argv[i], "-native") == 0) {
			ld_set_native_target(&ctx, NULL);
			if (i + 1 < argc && argv[i + 1][0] != '-' &&
			    !ld_arg_looks_object(argv[i + 1])) {
				ld_set_native_target(&ctx, argv[++i]);
			}
		} else if (strncmp(argv[i], "-native=", 8) == 0) {
			ld_set_native_target(&ctx, argv[i] + 8);
		} else if (strcmp(argv[i], "-native-target") == 0 &&
		    i + 1 < argc) {
			ld_set_native_target(&ctx, argv[++i]);
		} else if (strcmp(argv[i], "-Ttext") == 0 && i + 1 < argc) {
			ctx.base_vaddr = strtoul(argv[++i], &end, 0);
			if (*end != '\0') {
				ld_usage();
				ld_free(&ctx);
				return (1);
			}
		} else if (argv[i][0] == '-') {
			ld_usage();
			ld_free(&ctx);
			return (1);
		} else if (ld_arg_looks_archive(argv[i])) {
			if (ld_open_archive(&ctx, argv[i]) != 0) {
				ld_free(&ctx);
				return (1);
			}
		} else if (ld_is_shared_object(argv[i])) {
			ctx.dynamic = 1;
			if (ld_load_dynlib(&ctx, argv[i]) != 0) {
				ld_free(&ctx);
				return (1);
			}
		} else if (ld_load_object(&ctx, argv[i]) != 0) {
			ld_free(&ctx);
			return (1);
		}
	}
	if (ctx.object_count == 0 && ctx.archive_count == 0 &&
	    ctx.dynlib_count == 0) {
		ld_usage();
		ld_free(&ctx);
		return (1);
	}
	if (ctx.native_enabled && ctx.dynamic) {
		return (ld_error(&ctx, "-native and a dynamic output are two "
		    "different kinds of program") != 0);
	}
	if (ctx.dynamic && ctx.relocatable) {
		return (ld_error(&ctx, "-r and a dynamic output cannot be "
		    "combined") != 0);
	}
	/* An archive only gives up the members that something asks for. */
	if (ctx.errors == 0) {
		(void)ld_resolve_archives(&ctx);
	}
	if (ctx.errors == 0 && ld_merge_sections(&ctx) == 0 &&
	    ctx.native_enabled) {
		(void)ld_emit_native_trampoline(&ctx);
	}
	if (ctx.errors == 0) {
		(void)ld_allocate_common(&ctx);
	}
	if (ctx.errors == 0 && ctx.relocatable) {
		(void)ld_write_relocatable_output(&ctx);
	} else if (ctx.errors == 0 && ctx.dynamic) {
		uint64_t	entry;

		if (!ctx.shared) {
			if (emit_buf_write(&ctx.interp, ctx.dynamic_linker,
			    strlen(ctx.dynamic_linker) + 1) != 0) {
				(void)ld_error(&ctx, "out of memory");
			}
		}
		if (ctx.errors == 0 && ld_dyn_collect(&ctx) == 0) {
			ld_layout_dynamic(&ctx);
			ld_finalize_common(&ctx);
			(void)ld_add_defsyms(&ctx);
			(void)ld_collect_globals(&ctx);
			entry = 0;
			if (ld_dyn_values(&ctx) == 0 &&
			    ld_dyn_tables(&ctx) == 0 &&
			    ld_apply_relocations(&ctx) == 0 &&
			    ctx.errors == 0) {
				if (ctx.rela_dyn.size !=
				    (size_t)ctx.rela_dyn_size) {
					(void)ld_error(&ctx, "internal: the "
					    "relocation count changed");
				} else if (ld_dyn_dynamic(&ctx) == 0) {
					if (!ctx.shared) {
						(void)ld_find_entry(&ctx,
						    &entry);
					}
					if (ctx.errors == 0) {
						(void)ld_write_dynamic_output(
						    &ctx, entry);
					}
				}
			}
		}
	} else if (ctx.errors == 0) {
		uint64_t	entry;

		ld_layout(&ctx);
		ld_finalize_common(&ctx);
		(void)ld_add_defsyms(&ctx);
		(void)ld_collect_globals(&ctx);
		(void)ld_patch_native_trampoline(&ctx);
		(void)ld_apply_relocations(&ctx);
		entry = 0;
		if (ctx.errors == 0 && ld_find_entry(&ctx, &entry) == 0 &&
		    ld_write_exec_output(&ctx, entry) == 0) {
			(void)ld_write_map(&ctx, entry);
		}
	}
	ld_free(&ctx);
	return (ctx.errors == 0 ? 0 : 1);
}
