// /*
//  * Copyright (c) 2026, otsos team
//  *
//  * Redistribution and use in source and binary forms, with or without
//  * modification, are permitted provided that the following conditions are met:
//  *
//  * 1. Redistributions of source code must retain the above copyright notice,
//  * this list of conditions and the following disclaimer.
//  *
//  * 2. Redistributions in binary form must reproduce the above copyright notice,
//  *    this list of conditions and the following disclaimer in the documentation
//  *    and/or other materials provided with the distribution.
//  *
//  * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  * POSSIBILITY OF SUCH DAMAGE.
//  */

const panic_mod = @import("panic");
pub const panic = panic_mod.panic;

const PAGE_SIZE: u64 = 4096;
const USER_LIMIT: u64 = 0x0000800000000000;
const DMAP_BASE: u64 = 0xFFFF800000000000;

const PTE_PRESENT: u64 = 0x1;
const PTE_RW: u64 = 0x2;
const PTE_USER: u64 = 0x4;
const PTE_NX: u64 = (@as(u64, 1) << 63);

const ELF_MAGIC: u32 = 0x464c457f;

const ELFCLASS64: u8 = 2;
const ELFDATA2LSB: u8 = 1;

const ET_EXEC: u16 = 2;
const ET_DYN: u16 = 3;
const EM_X86_64: u16 = 62;

const PT_LOAD: u32 = 1;
const PT_INTERP: u32 = 3;
const PT_PHDR: u32 = 6;
const PF_X: u32 = 0x1;
const PF_W: u32 = 0x2;
const ELF_INTERP_BASE: u64 = 0x40000000;

pub const elf64_ehdr_t = extern struct {
    e_ident: [16]u8,
    e_type: u16,
    e_machine: u16,
    e_version: u32,
    e_entry: u64,
    e_phoff: u64,
    e_shoff: u64,
    e_flags: u32,
    e_ehsize: u16,
    e_phentsize: u16,
    e_phnum: u16,
    e_shentsize: u16,
    e_shnum: u16,
    e_shstrndx: u16,
};

pub const elf64_phdr_t = extern struct {
    p_type: u32,
    p_flags: u32,
    p_offset: u64,
    p_vaddr: u64,
    p_paddr: u64,
    p_filesz: u64,
    p_memsz: u64,
    p_align: u64,
};

pub const elf64_shdr_t = extern struct {
    sh_name: u32,
    sh_type: u32,
    sh_flags: u64,
    sh_addr: u64,
    sh_offset: u64,
    sh_size: u64,
    sh_link: u32,
    sh_info: u32,
    sh_addralign: u64,
    sh_entsize: u64,
};

pub const elf_result_t = enum(c_int) {
    ELF_OK = 0,
    ELF_ERR_INVALID_MAGIC,
    ELF_ERR_INVALID_CLASS,
    ELF_ERR_INVALID_ENDIAN,
    ELF_ERR_INVALID_TYPE,
    ELF_ERR_INVALID_MACHINE,
    ELF_ERR_NO_SEGMENTS,
    ELF_ERR_INVALID_LAYOUT,
};

pub const elf_info_t = extern struct {
    header: *align(1) elf64_ehdr_t,
    phdrs: [*]align(1) elf64_phdr_t,
    entry_point: u64,
    load_addr_min: u64,
    load_addr_max: u64,
};

pub const elf_loadinfo_t = extern struct {
    entry: u64,
    load_base: u64,
    phdr_vaddr: u64,
    phent: u64,
    phnum: u64,
    e_type: u64,
    interp_off: u64,
    interp_len: u64,
    load_addr_max: u64,
    data_start: u64,
    data_end: u64,
};

extern fn printk(fmt: [*:0]const u8, ...) void;
extern fn kmem_alloc(size: usize) ?*anyopaque;
extern fn kmem_free(ptr: ?*anyopaque) void;
extern fn vm_page_alloc_phys(flags: u32) u64;
extern fn vm_page_free_phys(phys: u64) void;
extern fn memcpy(dst: *anyopaque, src: *const anyopaque, n: usize) *anyopaque;
extern fn memset(s: *anyopaque, c: c_int, n: usize) *anyopaque;
extern fn pmap_enter(vaddr: u64, paddr: u64, flags: u64) void;
extern fn pmap_extract(vaddr: u64) u64;
extern fn pmap_extract_flags(vaddr: u64) u64;

inline fn u64_to_usize(value: u64) usize {
    return @intCast(value);
}

inline fn u64_to_ptr(value: u64) *anyopaque {
    return @ptrFromInt(u64_to_usize(value));
}
inline fn phys_to_ptr(value: u64) *anyopaque {
    return u64_to_ptr(value + DMAP_BASE);
}

inline fn u64_to_ptr_dbg(value: u64) ?*anyopaque {
    return @ptrFromInt(u64_to_usize(value));
}

inline fn data_as_bytes(data: *anyopaque) [*]u8 {
    return @ptrCast(data);
}

pub export fn elf_strerror(result: elf_result_t) [*:0]const u8 {
    return switch (result) {
        .ELF_OK => "OK",
        .ELF_ERR_INVALID_MAGIC => "Invalid ELF magic",
        .ELF_ERR_INVALID_CLASS => "Invalid ELF class (not 64-bit)",
        .ELF_ERR_INVALID_ENDIAN => "Invalid endianness (not little-endian)",
        .ELF_ERR_INVALID_TYPE => "Invalid ELF type (not executable)",
        .ELF_ERR_INVALID_MACHINE => "Invalid machine (not x86_64)",
        .ELF_ERR_NO_SEGMENTS => "No loadable segments",
        .ELF_ERR_INVALID_LAYOUT => "Invalid ELF bounds or layout",
    };
}

pub export fn elf_validate(data: *anyopaque, size: u64) elf_result_t {
    if (size < @sizeOf(elf64_ehdr_t)) {
        return .ELF_ERR_INVALID_MAGIC;
    }

    const ehdr: *align(1) const elf64_ehdr_t = @ptrCast(data);

    const magic: u32 = @as(u32, ehdr.e_ident[0]) |
        (@as(u32, ehdr.e_ident[1]) << 8) |
        (@as(u32, ehdr.e_ident[2]) << 16) |
        (@as(u32, ehdr.e_ident[3]) << 24);

    if (magic != ELF_MAGIC) {
        return .ELF_ERR_INVALID_MAGIC;
    }

    if (ehdr.e_ident[4] != ELFCLASS64) {
        return .ELF_ERR_INVALID_CLASS;
    }

    if (ehdr.e_ident[5] != ELFDATA2LSB) {
        return .ELF_ERR_INVALID_ENDIAN;
    }

    if (ehdr.e_type != ET_EXEC and ehdr.e_type != ET_DYN) {
        return .ELF_ERR_INVALID_TYPE;
    }

    if (ehdr.e_machine != EM_X86_64) {
        return .ELF_ERR_INVALID_MACHINE;
    }

    if (ehdr.e_phnum == 0) {
        return .ELF_ERR_NO_SEGMENTS;
    }
    if (ehdr.e_ident[6] != 1 or ehdr.e_version != 1 or
        ehdr.e_ehsize != @sizeOf(elf64_ehdr_t) or
        ehdr.e_phentsize != @sizeOf(elf64_phdr_t) or
        ehdr.e_phoff > size or
        @as(u64, ehdr.e_phnum) >
            (size - ehdr.e_phoff) / @sizeOf(elf64_phdr_t))
    {
        return .ELF_ERR_INVALID_LAYOUT;
    }
    const bytes = data_as_bytes(data);
    const phdrs: [*]align(1) const elf64_phdr_t =
        @ptrCast(bytes + u64_to_usize(ehdr.e_phoff));
    var loads: u16 = 0;
    var interp_seen = false;
    for (phdrs[0..ehdr.e_phnum]) |phdr| {
        if (phdr.p_offset > size or phdr.p_filesz > size - phdr.p_offset)
            return .ELF_ERR_INVALID_LAYOUT;
        if (phdr.p_type == PT_LOAD) {
            if (phdr.p_filesz > phdr.p_memsz or
                (phdr.p_align > 1 and
                    (phdr.p_align & (phdr.p_align - 1) != 0 or
                    phdr.p_vaddr % phdr.p_align !=
                        phdr.p_offset % phdr.p_align)))
                return .ELF_ERR_INVALID_LAYOUT;
            if (phdr.p_memsz != 0) loads += 1;
        } else if (phdr.p_type == PT_INTERP) {
            if (interp_seen or phdr.p_filesz < 2 or
                phdr.p_filesz > 4096 or
                bytes[u64_to_usize(phdr.p_offset + phdr.p_filesz - 1)] != 0)
                return .ELF_ERR_INVALID_LAYOUT;
            interp_seen = true;
        }
    }
    if (loads == 0) return .ELF_ERR_NO_SEGMENTS;
    return .ELF_OK;
}

pub export fn elf_parse(data: *anyopaque, size: u64, info: *elf_info_t) elf_result_t {
    const result = elf_validate(data, size);
    if (result != .ELF_OK) {
        return result;
    }

    const ehdr: *align(1) elf64_ehdr_t = @ptrCast(data);
    const base = data_as_bytes(data);
    const phdrs: [*]align(1) elf64_phdr_t = @ptrCast(base + u64_to_usize(ehdr.e_phoff));

    info.header = ehdr;
    info.phdrs = phdrs;

    const load_base: u64 = if (ehdr.e_type == ET_DYN) 0x400000 else 0;
    if (!validate_addresses(info, load_base))
        return .ELF_ERR_INVALID_LAYOUT;
    info.entry_point = ehdr.e_entry + load_base;
    info.load_addr_min = ~@as(u64, 0);
    info.load_addr_max = 0;

    var i: u16 = 0;
    while (i < ehdr.e_phnum) : (i += 1) {
        const phdr = &phdrs[i];

        if (phdr.p_type != PT_LOAD or phdr.p_memsz == 0) {
            continue;
        }

        if (phdr.p_vaddr + load_base < info.load_addr_min) {
            info.load_addr_min = phdr.p_vaddr + load_base;
        }

        const end_addr = phdr.p_vaddr + phdr.p_memsz + load_base;
        if (end_addr > info.load_addr_max) {
            info.load_addr_max = end_addr;
        }
    }

    return .ELF_OK;
}


fn validate_addresses(info: *const elf_info_t, load_base: u64) bool {
    if (load_base >= USER_LIMIT or
        info.header.e_entry >= USER_LIMIT - load_base) return false;
    const entry = info.header.e_entry + load_base;
    var executable_entry = false;
    for (info.phdrs[0..info.header.e_phnum]) |phdr| {
        if (phdr.p_type != PT_LOAD or phdr.p_memsz == 0) continue;
        if (phdr.p_vaddr >= USER_LIMIT - load_base) return false;
        const start = phdr.p_vaddr + load_base;
        if (start < PAGE_SIZE or phdr.p_memsz > USER_LIMIT - start)
            return false;
        if ((phdr.p_flags & PF_X) != 0 and entry >= start and
            entry - start < phdr.p_memsz) executable_entry = true;
    }
    return executable_entry;
}

const load_event_t = struct {
	address: u64,
	loads: i32,
	writable: i32,
	executable: i32,
};

fn load_events_sift_down(events: [*]load_event_t, count: usize,
    start: usize) void
{
	if (start >= count) @panic("ELF permission heap root out of bounds");
	var root = start;
	const value = events[root];

	// A parent below count / 2 always has a left child below count.
	while (root < count / 2) {
		var child = root * 2 + 1;
		if (child + 1 < count and
		    events[child].address < events[child + 1].address)
		{
			child += 1;
		}
		if (value.address >= events[child].address) break;
		events[root] = events[child];
		root = child;
	}
	events[root] = value;
}

fn sort_load_events(events: [*]load_event_t, count: usize) void {
	if (count < 2) return;
	var index = count / 2;
	while (index != 0) {
		index -= 1;
		load_events_sift_down(events, count, index);
	}
	var end = count;
	while (end > 1) {
		end -= 1;
		const value = events[0];
		events[0] = events[end];
		events[end] = value;
		load_events_sift_down(events, end, 0);
	}
}

fn allocate_page(page: u64, flags: u64) bool {
    if (pmap_extract(page) != 0)
        return (pmap_extract_flags(page) & PTE_USER) != 0;
    const phys = vm_page_alloc_phys(0);
    if (phys == 0) return false;
    _ = memset(phys_to_ptr(phys), 0, u64_to_usize(PAGE_SIZE));
    pmap_enter(page, phys, flags);
    if (pmap_extract(page) != phys) {
        vm_page_free_phys(phys);
        return false;
    }
    return true;
}

// Sweep aligned boundaries so each page is visited once per pass.
fn prepare_load_pages(events: []const load_event_t, allocate: bool) bool {
	var loads: i32 = 0;
	var writable: i32 = 0;
	var executable: i32 = 0;
	var page: u64 = 0;

	for (events) |event| {
		if (loads > 0) {
			var flags: u64 = PTE_PRESENT | PTE_USER | PTE_NX;
			if (writable > 0) flags |= PTE_RW;
			if (executable > 0) flags &= ~PTE_NX;
			while (page < event.address) : (page += PAGE_SIZE) {
				if (allocate) {
					if (!allocate_page(page, flags)) {
						return false;
					}
				} else if (pmap_extract(page) != 0) {
					return false;
				}
			}
		}
		loads += event.loads;
		writable += event.writable;
		executable += event.executable;
		page = event.address;
	}
	return true;
}

// All addresses and source extents are checked before changing page tables.
// Direct-map copies let final read-only/executable permissions apply at once.
fn copy_segment(data: *anyopaque, vaddr: u64, filesz: u64,
    memsz: u64, offset: u64) bool
{
    var done: u64 = 0;
    while (done < memsz) {
        const va = vaddr + done;
        const phys = pmap_extract(va);
        if (phys == 0 or (pmap_extract_flags(va) & PTE_USER) == 0)
            return false;
        const count = @min(memsz - done, PAGE_SIZE - (va & (PAGE_SIZE - 1)));
        const copied = if (done < filesz) @min(count, filesz - done) else 0;
        if (copied != 0) {
            _ = memcpy(phys_to_ptr(phys),
                data_as_bytes(data) + u64_to_usize(offset + done),
                u64_to_usize(copied));
        }
        if (count > copied) {
            _ = memset(phys_to_ptr(phys + copied), 0,
                u64_to_usize(count - copied));
        }
        done += count;
    }
    return true;
}

fn load_segments(data: *anyopaque, info: *const elf_info_t,
    load_base: u64) bool
{
	if (!validate_addresses(info, load_base) or
	    compute_phdr_vaddr(info, load_base) == 0) return false;

	var count: usize = 0;
	for (info.phdrs[0..info.header.e_phnum]) |phdr| {
		if (phdr.p_type == PT_LOAD and phdr.p_memsz != 0) count += 2;
	}
	const storage = kmem_alloc(count * @sizeOf(load_event_t)) orelse
		return false;
	defer kmem_free(storage);
	const events: [*]load_event_t = @ptrCast(@alignCast(storage));
	var index: usize = 0;
	for (info.phdrs[0..info.header.e_phnum]) |phdr| {
		if (phdr.p_type != PT_LOAD or phdr.p_memsz == 0) continue;
		const start = phdr.p_vaddr + load_base;
		const end = start + phdr.p_memsz;
		const writable: i32 = if ((phdr.p_flags & PF_W) != 0) 1 else 0;
		const executable: i32 = if ((phdr.p_flags & PF_X) != 0) 1 else 0;
		events[index] = .{
			.address = start & ~(PAGE_SIZE - 1),
			.loads = 1,
			.writable = writable,
			.executable = executable,
		};
		events[index + 1] = .{
			.address = (end + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1),
			.loads = -1,
			.writable = -writable,
			.executable = -executable,
		};
		index += 2;
	}
	sort_load_events(events, count);

	// Preflight every page before allocating any part of the image.
	if (!prepare_load_pages(events[0..count], false)) return false;
	if (!prepare_load_pages(events[0..count], true)) return false;

	// Preserve file/BSS copy order for overlapping PT_LOAD segments.
	for (info.phdrs[0..info.header.e_phnum]) |phdr| {
		if (phdr.p_type != PT_LOAD or phdr.p_memsz == 0) continue;
		const start = phdr.p_vaddr + load_base;
		if (!copy_segment(data, start, phdr.p_filesz,
		    phdr.p_memsz, phdr.p_offset)) return false;
	}
	return true;
}

fn compute_phdr_vaddr(info: *const elf_info_t, load_base: u64) u64 {
    const ehdr = info.header;
    const table_size = @as(u64, ehdr.e_phnum) * @sizeOf(elf64_phdr_t);
    for (info.phdrs[0..ehdr.e_phnum]) |phdr| {
        if (phdr.p_type != PT_LOAD or ehdr.e_phoff < phdr.p_offset)
            continue;
        const delta = ehdr.e_phoff - phdr.p_offset;
        if (delta <= phdr.p_filesz and table_size <= phdr.p_filesz - delta)
            return phdr.p_vaddr + load_base + delta;
    }
    for (info.phdrs[0..ehdr.e_phnum]) |phdr| {
        if (phdr.p_type != PT_LOAD or phdr.p_memsz == 0) continue;
        const start = phdr.p_vaddr + load_base;
        if (phdr.p_offset > start or start - phdr.p_offset < PAGE_SIZE or
            ehdr.e_phoff + table_size > phdr.p_offset) return 0;
        return start - phdr.p_offset + ehdr.e_phoff;
    }
    return 0;
}

fn map_elf_headers(data: *anyopaque, info: *const elf_info_t,
    load_base: u64) bool
{
    const ehdr = info.header;
    const phaddr = compute_phdr_vaddr(info, load_base);
    if (phaddr == 0) return false;
    const table_size = @as(u64, ehdr.e_phnum) * @sizeOf(elf64_phdr_t);
    // The complete table may already belong to a PT_LOAD segment.
    for (info.phdrs[0..ehdr.e_phnum]) |phdr| {
        if (phdr.p_type != PT_LOAD or ehdr.e_phoff < phdr.p_offset)
            continue;
        const delta = ehdr.e_phoff - phdr.p_offset;
        if (delta <= phdr.p_filesz and table_size <= phdr.p_filesz - delta)
            return true;
    }
    const start = phaddr - ehdr.e_phoff;
    const size = ehdr.e_phoff + table_size;
    if (start < PAGE_SIZE or start >= USER_LIMIT or size > USER_LIMIT - start)
        return false;
    var page = start & ~(PAGE_SIZE - 1);
    while (page < start + size) : (page += PAGE_SIZE) {
        if (!allocate_page(page, PTE_PRESENT | PTE_USER | PTE_NX))
            return false;
    }
    return copy_segment(data, start, size, size, 0);
}

fn find_interp(info: *const elf_info_t, off: *u64, len: *u64) void {
    off.* = 0;
    len.* = 0;
    var i: u16 = 0;
    while (i < info.header.e_phnum) : (i += 1) {
        const phdr = &info.phdrs[i];
        if (phdr.p_type == PT_INTERP) {
            off.* = phdr.p_offset;
            len.* = phdr.p_filesz;
            return;
        }
    }
}

pub export fn elf_load(data: *anyopaque, size: u64) u64 {
    var info: elf_info_t = undefined;
    const result = elf_parse(data, size, &info);

    if (result != .ELF_OK) {
        printk("[ELF] error: %s\n", elf_strerror(result));
        return 0;
    }

    const load_base: u64 = if (info.header.e_type == ET_DYN) 0x400000 else 0;

    printk(
        "[ELF] loading: entry=%p, segments=%d\n",
        u64_to_ptr(info.entry_point),
        @as(c_int, @intCast(info.header.e_phnum)),
    );
    printk(
        "[ELF] Load range: %p - %p\n",
        u64_to_ptr(info.load_addr_min),
        u64_to_ptr(info.load_addr_max),
    );

    if (!load_segments(data, &info, load_base)) {
        return 0;
    }

    if (!map_elf_headers(data, &info, load_base)) {
        printk("[ELF] Error: Failed to map ELF headers\n");
        return 0;
    }

    printk("[ELF] Load complete, entry point: %p\n", u64_to_ptr(info.entry_point));
    return info.entry_point;
}


pub export fn elf_load_full(data: *anyopaque, size: u64, out: *elf_loadinfo_t) u64 {
    var info: elf_info_t = undefined;
    const result = elf_parse(data, size, &info);
    if (result != .ELF_OK) {
        printk("[ELF] error: %s\n", elf_strerror(result));
        return 0;
    }

    const load_base: u64 = if (info.header.e_type == ET_DYN) 0x400000 else 0;

    if (!load_segments(data, &info, load_base)) {
        return 0;
    }

    if (!map_elf_headers(data, &info, load_base)) {
        printk("[ELF] Error: Failed to map ELF headers\n");
        return 0;
    }

    out.entry = info.entry_point;
    out.load_base = load_base;
    out.phdr_vaddr = compute_phdr_vaddr(&info, load_base);
    out.phent = info.header.e_phentsize;
    out.phnum = info.header.e_phnum;
    out.e_type = info.header.e_type;
    out.interp_off = 0;
    out.interp_len = 0;
    find_interp(&info, &out.interp_off, &out.interp_len);
    out.load_addr_max = info.load_addr_max;

    out.data_start = 0;
    out.data_end = 0;
    const page_size: u64 = 4096;
    const page_mask: u64 = page_size - 1;
    var phdr_i: u16 = 0;
    while (phdr_i < info.header.e_phnum) : (phdr_i += 1) {
        const phdr = &info.phdrs[phdr_i];
        if (phdr.p_type == PT_LOAD and phdr.p_memsz != 0 and
            (phdr.p_flags & PF_W) != 0) {
            const vaddr = phdr.p_vaddr + load_base;
            const seg_start = vaddr & ~page_mask;
            const seg_end = (vaddr + phdr.p_memsz + page_mask) & ~page_mask;
            if (out.data_start == 0 or seg_start < out.data_start)
                out.data_start = seg_start;
            if (seg_end > out.data_end)
                out.data_end = seg_end;
        }
    }

    printk(
        "[ELF] main loaded: entry=%p phdr=%p phnum=%d interp_len=%d data=[%p, %p)\n",
        u64_to_ptr_dbg(out.entry),
        u64_to_ptr_dbg(out.phdr_vaddr),
        @as(c_int, @intCast(out.phnum)),
        @as(c_int, @intCast(out.interp_len)),
        u64_to_ptr_dbg(out.data_start),
        u64_to_ptr_dbg(out.data_end),
    );
    return info.entry_point;
}
pub export fn elf_load_interp(data: *anyopaque, size: u64, load_base: u64) u64 {
    var info: elf_info_t = undefined;
    const result = elf_parse(data, size, &info);
    if (result != .ELF_OK) {
        printk("[ELF] interp error: %s\n", elf_strerror(result));
        return 0;
    }

    const base: u64 = if (info.header.e_type == ET_DYN) load_base else 0;

    if (!load_segments(data, &info, base)) {
        return 0;
    }

    const entry = info.header.e_entry + base;
    printk("[ELF] loaded interp: base=%p entry=%p\n", u64_to_ptr_dbg(base), u64_to_ptr_dbg(entry));
    return entry;
}
