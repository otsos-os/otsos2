/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type char as 8 bit character
$define %type size_t as unsigned byte count
$define %type process_t as process state, maps and descriptors
$define %type process_image_t as immutable executable and startup arguments
$define %type thread_t as thread state, saved registers and kernel stack
$define %type vnode_t as reference counted filesystem node
$define %type posix_stat_t as POSIX file metadata
$define %type auxv_desc_t as ELF auxiliary vector fields
$define %type elf_loadinfo_t as ELF image load metadata

$define %func copy_user_string as function with args const char *user, size_t
	max_len
$define %func copy_user_string_array as function with args const char *const
	*user, char ***out, int max_count
$define %func free_string_array as procedure with args char **arr
$define %func read_file_into_buffer as function with args const char *, u8 **,
	u32 *, char *const *, u32, process_image_t **
$define %func allocate_user_stack as function with args process_t *proc
$define %func build_user_stack as function with args char **argv, int argc, char
	**envp, int envc, const auxv_desc_t *aux, u64 *out_rsp, u64 *out_argv,
	u64 *out_envp
$define %func copy_process_name as procedure with args char *dst, const char
	*path
$define %func free_spawn_cr3 as procedure with args u64 cr3
$define %func api_proc_spawn as function with args const struct
	api_proc_spawn_args *uargs

*/

/* !SPACE!

$space %internal copy_user_string
$space %internal copy_user_string_array
$space %internal free_string_array
$space %internal read_file_into_buffer
$space %internal allocate_user_stack
$space %internal build_user_stack
$space %internal copy_process_name
$space %internal free_spawn_cr3
$space %export api_proc_spawn

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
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

#include <kernel/io/io.h>
#include <kernel/gdt.h>
#include <mm/vm/pmap.h>
#include <mm/vm/vm_page.h>
#include <kernel/api/api.h>
#include <kernel/api/session.h>
#include <kernel/api/auxv.h>
#include <kernel/api/posix/posix.h>
#include <kernel/crypto/rng/rng.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/process.h>
#include <kernel/scheduler.h>
#include <kernel/thread.h>
#include <kernel/useraddr.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/vm/vm_map.h>
#include <userland/elf.h>
#include <userland/userspace.h>

#define SPAWN_MAX_ARGS 64
#define SPAWN_MAX_ENVP 64
#define SPAWN_MAX_STR 256

static char *
copy_user_string(const char *user, size_t max_len)
{
	char	*out;
	size_t	len;

	if (!user) {
		return (NULL);
	}
	if (!user_range_fault_in(user, 1, 0)) {
		return (NULL);
	}

	len = 0;
	while (len < max_len) {
		if (!user_range_fault_in(user + len, 1, 0)) {
			return (NULL);
		}
		if (user[len] == '\0') {
			break;
		}
		len++;
	}

	if (len == max_len) {
		return (NULL);
	}

	out = (char *)kmem_calloc(len + 1, 1);
	if (!out) {
		return (NULL);
	}
	memcpy(out, user, len);
	out[len] = '\0';
	return (out);
}

static int
copy_user_string_array(const char *const *user, char ***out, int max_count)
{
	char	**arr;
	int	count, i;

	if (!user) {
		*out = NULL;
		return (0);
	}

	if (!is_user_address(user, sizeof(char *))) {
		return (-API_ERR_BAD_ADDR);
	}

	arr = (char **)kmem_calloc(max_count + 1, sizeof(char *));
	if (!arr) {
		return (-API_ERR_NO_MEMORY);
	}

	count = 0;
	while (count < max_count) {
		const char	*ptr;
		char		*copy;

		if (!is_user_address(&user[count], sizeof(char *))) {
			break;
		}
		ptr = user[count];
		if (!ptr) {
			break;
		}
		copy = copy_user_string(ptr, SPAWN_MAX_STR);
		if (!copy) {
			for (i = 0; i < count; i++) {
				kmem_free(arr[i]);
			}
			kmem_free(arr);
			return (-API_ERR_BAD_ADDR);
		}
		arr[count++] = copy;
	}

	if (count == max_count) {
		if (is_user_address(&user[count], sizeof(char *)) &&
		    user[count] != NULL) {
			for (i = 0; i < count; i++) {
				kmem_free(arr[i]);
			}
			kmem_free(arr);
			return (-API_ERR_TOO_BIG);
		}
	}

	arr[count] = NULL;
	*out = arr;
	return (count);
}

static void
free_string_array(char **arr)
{
	int	i;

	if (!arr) {
		return;
	}
	for (i = 0; arr[i]; i++) {
		kmem_free(arr[i]);
	}
	kmem_free(arr);
}

static int
read_file_into_buffer(const char *path, u8 **out_buf, u32 *out_size,
    char *const *argv, u32 argc, process_image_t **out_image)
{
	posix_stat_t	st;
	vnode_t		*vn;
	u8		*buf;
	u32		size, bytes_read;
	int		ret;

	if (out_image != NULL) {
		*out_image = NULL;
	}
	if (vfs_resolve(path, &vn) != 0 || vn == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	if (!vnode_can_exec(vn)) {
		vnode_release(vn);
		return (-API_ERR_ACCESS);
	}

	if (vn->type == VDIR) {
		vnode_release(vn);
		return (-API_ERR_BAD_IMAGE);
	}

	if (vnode_stat(vn, &st) != 0) {
		vnode_release(vn);
		return (-API_ERR_IO);
	}

	size = (u32)st.st_size;
	if (size == 0) {
		vnode_release(vn);
		return (-API_ERR_BAD_IMAGE);
	}

	printk("[SPAWN] exec file '%s' size=%u\n", path, size);

	buf = (u8 *)kmem_alloc(size);
	if (!buf) {
		vnode_release(vn);
		return (-API_ERR_NO_MEMORY);
	}

	printk("[SPAWN] buffer at %p\n", (void *)buf);

	bytes_read = 0;
	{
		int	n;

		n = vnode_read(vn, buf, size, 0);
		if (n < 0) {
			vnode_release(vn);
			kmem_free(buf);
			return (-API_ERR_IO);
		}
		bytes_read = (u32)n;
	}

	printk("[SPAWN] read %u bytes of '%s'\n", bytes_read, path);

	if (bytes_read != size) {
		vnode_release(vn);
		kmem_free(buf);
		return (-API_ERR_IO);
	}
	if (out_image != NULL) {
		ret = process_image_create(vn, argv, argc, out_image);
		if (ret != 0) {
			vnode_release(vn);
			kmem_free(buf);
			return (ret);
		}
	}
	vnode_release(vn);

	*out_buf = buf;
	*out_size = size;
	return (0);
}

static u64
allocate_user_stack(process_t *proc)
{
	if (vm_map_create_user_stack(&proc->vm_map) != 0) {
		return (0);
	}
	return (USER_STACK_BASE);
}

#define SPAWN_AUXV_COUNT 14

static int
build_user_stack(char **argv, int argc, char **envp, int envc,
    const auxv_desc_t *aux, u64 *out_rsp, u64 *out_argv, u64 *out_envp)
{
	u64	aux_pairs[SPAWN_AUXV_COUNT - 1][2];
	u64	*argv_ptrs, *envp_ptrs;
	u64	sp, stack_min, execfn_addr, at_random_addr;
	u64	words, total, envp_addr, argv_addr;
	size_t	execfn_len;
	int	i;

	sp = USER_STACK_BASE & ~0xFULL;
	stack_min = USER_STACK_TOP;
	argv_ptrs = (u64 *)kmem_calloc(argc ? argc : 1, sizeof(u64));
	envp_ptrs = (u64 *)kmem_calloc(envc ? envc : 1, sizeof(u64));
	if (!argv_ptrs || !envp_ptrs) {
		kmem_free(argv_ptrs);
		kmem_free(envp_ptrs);
		return (-API_ERR_NO_MEMORY);
	}

	for (i = envc - 1; i >= 0; i--) {
		size_t	len;

		len = strlen(envp[i]) + 1;
		if (sp < stack_min + len) {
			kmem_free(argv_ptrs);
			kmem_free(envp_ptrs);
			return (-API_ERR_TOO_BIG);
		}
		sp -= len;
		memcpy((void *)sp, envp[i], len);
		envp_ptrs[i] = sp;
	}

	for (i = argc - 1; i >= 0; i--) {
		size_t	len;

		len = strlen(argv[i]) + 1;
		if (sp < stack_min + len) {
			kmem_free(argv_ptrs);
			kmem_free(envp_ptrs);
			return (-API_ERR_TOO_BIG);
		}
		sp -= len;
		memcpy((void *)sp, argv[i], len);
		argv_ptrs[i] = sp;
	}

	execfn_len = strlen(aux->execfn) + 1;
	if (sp < stack_min + execfn_len) {
		kmem_free(argv_ptrs);
		kmem_free(envp_ptrs);
		return (-API_ERR_TOO_BIG);
	}
	sp -= execfn_len;
	memcpy((void *)sp, aux->execfn, execfn_len);
	execfn_addr = sp;

	sp &= ~0xFULL;
	if (sp < stack_min + 16) {
		kmem_free(argv_ptrs);
		kmem_free(envp_ptrs);
		return (-API_ERR_TOO_BIG);
	}
	sp -= 16;
	at_random_addr = sp;
	if (crypto_rng_bytes((u8 *)sp, 16) != 0) {
		memset((void *)sp, 0, 16);
	}

	sp &= ~0xFULL;

	words = 1			/* argc */
	    + (u64)argc + 1		/* argv[] + NULL */
	    + (u64)envc + 1		/* envp[] + NULL */
	    + 2 * SPAWN_AUXV_COUNT;	/* auxv pairs incl AT_NULL */

	total = words * 8;
	if (sp < stack_min + total + 8) {
		kmem_free(argv_ptrs);
		kmem_free(envp_ptrs);
		return (-API_ERR_TOO_BIG);
	}
	/* ELF process entry requires RSP % 16 == 0, rather than a call frame. */
	if (((sp - total) & 0xFULL) != 0) {
		sp -= 8;
	}

	sp -= 8;
	*(u64 *)sp = 0; // AT_NULL.a_val
	sp -= 8;
	*(u64 *)sp = AT_NULL; // AT_NULL.a_type

	aux_pairs[0][0] = AT_PHDR;
	aux_pairs[0][1] = aux->at_phdr;
	aux_pairs[1][0] = AT_PHENT;
	aux_pairs[1][1] = aux->at_phent;
	aux_pairs[2][0] = AT_PHNUM;
	aux_pairs[2][1] = aux->at_phnum;
	aux_pairs[3][0] = AT_ENTRY;
	aux_pairs[3][1] = aux->at_entry;
	aux_pairs[4][0] = AT_BASE;
	aux_pairs[4][1] = aux->at_base;
	aux_pairs[5][0] = AT_PAGESZ;
	aux_pairs[5][1] = aux->at_pagesz;
	aux_pairs[6][0] = AT_RANDOM;
	aux_pairs[6][1] = at_random_addr;
	aux_pairs[7][0] = AT_UID;
	aux_pairs[7][1] = aux->at_uid;
	aux_pairs[8][0] = AT_EUID;
	aux_pairs[8][1] = aux->at_euid;
	aux_pairs[9][0] = AT_GID;
	aux_pairs[9][1] = aux->at_gid;
	aux_pairs[10][0] = AT_EGID;
	aux_pairs[10][1] = aux->at_egid;
	aux_pairs[11][0] = AT_SECURE;
	aux_pairs[11][1] = aux->at_secure;
	aux_pairs[12][0] = AT_EXECFN;
	aux_pairs[12][1] = execfn_addr;
	for (i = SPAWN_AUXV_COUNT - 2; i >= 0; i--) {
		sp -= 8;
		*(u64 *)sp = aux_pairs[i][1];
		sp -= 8;
		*(u64 *)sp = aux_pairs[i][0];
	}

	sp -= 8;
	*(u64 *)sp = 0;
	for (i = envc - 1; i >= 0; i--) {
		sp -= 8;
		*(u64 *)sp = envp_ptrs[i];
	}

	envp_addr = sp;

	sp -= 8;
	*(u64 *)sp = 0;
	for (i = argc - 1; i >= 0; i--) {
		sp -= 8;
		*(u64 *)sp = argv_ptrs[i];
	}

	argv_addr = sp;

	sp -= 8;
	*(u64 *)sp = (u64)argc;

	*out_rsp = sp;
	*out_argv = argv_addr;
	*out_envp = envp_addr;

	kmem_free(argv_ptrs);
	kmem_free(envp_ptrs);
	return (0);
}

static void
copy_process_name(char *dst, const char *path)
{
	const char	*base, *p;
	int		i;

	base = path;
	for (p = path; *p; p++) {
		if (*p == '/') {
			base = p + 1;
		}
	}

	memset(dst, 0, PROCESS_NAME_LEN);
	for (i = 0; i < PROCESS_NAME_LEN - 1 && base[i]; i++) {
		dst[i] = base[i];
	}
}

static void
free_spawn_cr3(u64 cr3)
{
	if (!cr3) {
		return;
	}
	pmap_destroy(cr3);
}

int
api_proc_spawn(const struct api_proc_spawn_args *uargs)
{
	struct api_proc_spawn_args	args;
	elf_loadinfo_t			li;
	auxv_desc_t			aux;
	process_t			*parent, *child;
	process_image_t			*image;
	thread_t			*td;
	char				*kpath, **kargv, **kenvp;
	u8				*elf_buf;
	u64				current_cr3, args_phys;
	u64				new_cr3, old_cr3, entry, user_stack;
	u64				new_rsp, argv_addr, envp_addr;
	u32				elf_size, pid;
	int				child_personality, argc, envc, err;

	parent = process_current();
	if (!parent) {
		printk("[SPAWN] Error: no current process\n");
		return (-API_ERR_BAD_VALUE);
	}

	if (!uargs || !is_user_address(uargs, sizeof(args))) {
		printk("[SPAWN] Error: invalid user spawn args %p\n",
		    (void *)uargs);
		return (-API_ERR_BAD_ADDR);
	}

	current_cr3 = pmap_get_cr3();
	args_phys = pmap_extract((u64)uargs);
	memcpy(&args, uargs, sizeof(args));
	if (args.size < sizeof(args) ||
	    (args.flags & ~API_PROC_SPAWN_SET_STDIO) != 0 ||
	    args.reserved != 0 || args.reserved2 != 0) {
		printk("[SPAWN] Error: bad args size=%u flags=0x%x abi=%u "
		       "pid=%d uargs=%p phys=%p cr3=%p parent_cr3=%p\n",
		    args.size, args.flags, args.abi, parent->pid,
		    (void *)uargs, (void *)args_phys, (void *)current_cr3,
		    (void *)parent->cr3);
		return (-API_ERR_BAD_VALUE);
	}

	switch (args.abi) {
	case API_PROC_SPAWN_ABI_POSIX:
		child_personality = PERSONALITY_POSIX;
		break;
	case API_PROC_SPAWN_ABI_NATIVE:
		child_personality = PERSONALITY_OTSOS;
		break;
	default:
		printk("[SPAWN] Error: bad abi %u\n", args.abi);
		return (-API_ERR_BAD_VALUE);
	}

	if (!is_user_address(args.path, 1)) {
		printk("[SPAWN] Error: invalid user path pointer %p\n",
		    (void *)args.path);
		return (-API_ERR_BAD_ADDR);
	}

	kpath = copy_user_string(args.path, SPAWN_MAX_STR);
	if (!kpath) {
		printk("[SPAWN] Error: failed to copy user path\n");
		return (-API_ERR_BAD_ADDR);
	}

	kargv = NULL;
	kenvp = NULL;
	argc = copy_user_string_array(args.argv, &kargv, SPAWN_MAX_ARGS);
	if (argc < 0) {
		printk("[SPAWN] Error: failed to copy argv\n");
		kmem_free(kpath);
		return (argc);
	}
	envc = copy_user_string_array(args.envp, &kenvp, SPAWN_MAX_ENVP);
	if (envc < 0) {
		printk("[SPAWN] Error: failed to copy envp\n");
		free_string_array(kargv);
		kmem_free(kpath);
		return (envc);
	}

	elf_buf = NULL;
	elf_size = 0;
	image = NULL;
	err = read_file_into_buffer(kpath, &elf_buf, &elf_size, kargv,
	    (u32)argc, &image);
	if (err < 0) {
		printk("[SPAWN] Error: failed to read file '%s'\n", kpath);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (err);
	}

	printk("[SPAWN] '%s' in memory (%u bytes)\n", kpath, elf_size);

	child = alloc_process();
	if (!child) {
		printk("[SPAWN] Error: no free process slots\n");
		process_image_release(image);
		kmem_free(elf_buf);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-API_ERR_RETRY);
	}
	memset(child, 0, sizeof(process_t));
	if (vm_map_init(&child->vm_map, 0, VM_MAP_STACK_END) != 0) {
		printk("[SPAWN] Error: failed to initialize child VM map\n");
		process_image_release(image);
		kmem_free(elf_buf);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}
	vm_map_hint_set(&child->vm_map, MMAP_BASE);

	new_cr3 = pmap_create();
	if (!new_cr3) {
		printk("[SPAWN] Error: failed to create address space\n");
		process_image_release(image);
		memset(child, 0, sizeof(process_t));
		kmem_free(elf_buf);
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}

	printk("[SPAWN] new address space: %p\n", (void *)new_cr3);

	old_cr3 = pmap_get_cr3();
	pmap_load(new_cr3);

	printk("[SPAWN] switched to cr3=%p, loading ELF...\n",
	    (void *)pmap_get_cr3());

	entry = elf_load_full(elf_buf, elf_size, &li);
	if (entry == 0) {
		printk("[SPAWN] Error: elf_load failed for '%s'\n", kpath);
		process_image_release(image);
		kmem_free(elf_buf);
		pmap_load(old_cr3);
		free_spawn_cr3(new_cr3);
		memset(child, 0, sizeof(process_t));
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-API_ERR_BAD_IMAGE);
	}

	aux.at_phdr = li.phdr_vaddr;
	aux.at_phent = li.phent;
	aux.at_phnum = li.phnum;
	aux.at_entry = li.entry;
	aux.at_base = 0;
	aux.at_pagesz = PAGE_SIZE;
	aux.at_uid = parent->uid;
	aux.at_euid = parent->euid;
	aux.at_gid = parent->gid;
	aux.at_egid = parent->egid;
	aux.at_secure = parent->uid != parent->euid ||
	    parent->gid != parent->egid;
	aux.execfn = kpath;

	if (li.interp_off != 0 && li.interp_len != 0) {
		char	interp_path[256];
		u8	*interp_buf;
		u64	ilen, interp_entry;
		u32	interp_size;
		int	ierr;

		ilen = li.interp_len;
		if (ilen > sizeof(interp_path)) {
			ilen = sizeof(interp_path);
		}
		memcpy(interp_path, (char *)elf_buf + li.interp_off, ilen);
		interp_path[ilen - 1] = '\0';
		kmem_free(elf_buf);
		elf_buf = NULL;

		printk("[SPAWN] PT_INTERP '%s'\n", interp_path);

		interp_buf = NULL;
		interp_size = 0;
		/* VFS reads may sleep and resume with the parent's CR3. */
		pmap_load(old_cr3);
		ierr = read_file_into_buffer(interp_path, &interp_buf,
		    &interp_size, NULL, 0, NULL);
		if (ierr < 0) {
			printk("[SPAWN] Error: cannot load interpreter '%s'\n",
			    interp_path);
			process_image_release(image);
			free_spawn_cr3(new_cr3);
			memset(child, 0, sizeof(process_t));
			free_string_array(kargv);
			free_string_array(kenvp);
			kmem_free(kpath);
			return (ierr);
		}

		pmap_load(new_cr3);
		interp_entry = elf_load_interp(interp_buf, interp_size,
		    ELF_INTERP_BASE);
		kmem_free(interp_buf);
		if (interp_entry == 0) {
			printk("[SPAWN] Error: failed to load interpreter "
			       "image\n");
			process_image_release(image);
			pmap_load(old_cr3);
			free_spawn_cr3(new_cr3);
			memset(child, 0, sizeof(process_t));
			free_string_array(kargv);
			free_string_array(kenvp);
			kmem_free(kpath);
			return (-API_ERR_BAD_IMAGE);
		}

		aux.at_base = ELF_INTERP_BASE;
		entry = interp_entry;
	} else {
		kmem_free(elf_buf);
		elf_buf = NULL;
	}

	child->cr3 = new_cr3;
	child->owns_address_space = 1;
	/* Keep the heap above the main ELF image, before POSIX init. */
	if (li.data_end != 0) {
		child->brk_min = li.data_end;
	} else if (li.load_addr_max != 0) {
		child->brk_min = (li.load_addr_max + PAGE_SIZE - 1) &
		    ~((u64)PAGE_SIZE - 1);
	} else {
		child->brk_min = MMAP_BASE;
	}

	user_stack = allocate_user_stack(child);
	if (user_stack == 0) {
		printk("[SPAWN] Error: allocate_user_stack failed\n");
		process_image_release(image);
		vm_map_free_all(&child->vm_map);
		pmap_load(old_cr3);
		free_spawn_cr3(new_cr3);
		memset(child, 0, sizeof(process_t));
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}

	new_rsp = 0;
	argv_addr = 0;
	envp_addr = 0;
	err = build_user_stack(kargv, argc, kenvp, envc, &aux, &new_rsp,
	    &argv_addr, &envp_addr);
	if (err < 0) {
		printk("[SPAWN] Error: build_user_stack failed\n");
		process_image_release(image);
		vm_map_free_all(&child->vm_map);
		pmap_load(old_cr3);
		free_spawn_cr3(new_cr3);
		memset(child, 0, sizeof(process_t));
		free_string_array(kargv);
		free_string_array(kenvp);
		kmem_free(kpath);
		return (err);
	}

	free_string_array(kargv);
	free_string_array(kenvp);
	pmap_load(old_cr3);

	pid = next_pid++;

	child->pid = pid;
	child->ppid = parent->pid;
	process_image_replace(child, image);
	image = NULL;
	copy_process_name(child->name, kpath);

	child->cr3 = new_cr3;
	child->entry_point = entry;
	child->user_stack = user_stack;

	child->owns_address_space = 1;
	child->preferred_cpu = -1;
	child->last_cpu = -1;
	/* Spawn inherits parent credentials for Linux-compatible privilege
	 * semantics.  A root parent creates a root child; the child can drop
	 * privileges via POSIX setuid/setgid if needed. */
	child->kusr_auth = parent->kusr_auth;
	child->uid = parent->uid;
	child->gid = parent->gid;
	child->euid = parent->euid;
	child->egid = parent->egid;
	child->suid = parent->suid;
	child->sgid = parent->sgid;
	if (api_inherit_handles(child, parent) != 0) {
		process_creation_abort(child);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}
	posix_init_process(child);
	if (posix_inherit_fds(child, parent) != 0 ||
	    api_session_fork(parent, child) != 0 ||
	    io_standard_inherit(child, parent) != 0) {
		process_creation_abort(child);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}
	child->personality = child_personality;
	/* Exec-like native spawn creates its own POSIX compatibility group. */
	child->posix_session.pgid = child->pid;
	if ((args.flags & API_PROC_SPAWN_SET_STDIO) != 0) {
		err = io_standard_assign(child, parent, args.standard_io);
		if (err != 0) {
			process_creation_abort(child);
			kmem_free(kpath);
			return (err);
		}
	}
	if (process_entity_attach(child) != 0) {
		process_creation_abort(child);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}
	scheduler_assign_process(child);
	if ((args.flags & API_PROC_SPAWN_SET_STDIO) != 0) {
		err = posix_stdio_assign(child);
		if (err != 0) {
			process_creation_abort(child);
			kmem_free(kpath);
			return (err);
		}
	}

	/* Create the main thread for the child process */
	td = thread_create(child, entry, new_rsp, USER_CS, USER_DS);
	if (!td) {
		printk("[SPAWN] Error: failed to create thread\n");
		process_creation_abort(child);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}

	td->context.rsp = new_rsp;
	td->context.rdi = (u64)argc;
	td->context.rsi = argv_addr;
	td->context.rdx = envp_addr;
	td->context.rax = 0;

	child->main_thread = td;
	child->cur_thread = td;

	printk("[SPAWN] Created '%s' (PID %d) from '%s'\n", child->name,
	    child->pid, kpath);
	kmem_free(kpath);

	return ((int)pid);
}
