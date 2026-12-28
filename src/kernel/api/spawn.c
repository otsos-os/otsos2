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
	u32 *, char *const *, u32, process_image_t **, const char *
$define %func allocate_user_stack as function with args process_t *proc
$define %func build_user_stack as function with args process_t *, char **argv,
	int argc, char **envp, int envc, const auxv_desc_t *aux, u64 *out_rsp,
	u64 *out_argv, u64 *out_envp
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
#include <kernel/scheduler/scheduler.h>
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
	char *out;

	out = kmem_alloc(max_len);
	if (out != NULL && copyinstr(user, out, max_len) != 0) {
		kmem_free(out);
		out = NULL;
	}
	return (out);
}

static int
copy_user_string_array(const char *const *user, char ***out, int max_count)
{
	const char *ptr;
	char **arr;
	int count, i, error;

	*out = NULL;
	if (user == NULL) {
		return (0);
	}
	arr = kmem_calloc(max_count + 1, sizeof(*arr));
	if (arr == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	error = -API_ERR_BAD_ADDR;
	for (count = 0; count <= max_count; count++) {
		if (copyin(&user[count], &ptr, sizeof(ptr)) != 0) {
			break;
		}
		if (ptr == NULL) {
			*out = arr;
			return (count);
		}
		if (count == max_count) {
			error = -API_ERR_TOO_BIG;
			break;
		}
		arr[count] = copy_user_string(ptr, SPAWN_MAX_STR);
		if (arr[count] == NULL) {
			break;
		}
	}
	for (i = 0; i < count; i++) {
		kmem_free(arr[i]);
	}
	kmem_free(arr);
	return (error);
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
    char *const *argv, u32 argc, process_image_t **out_image,
    const char *altroot)
{
	posix_stat_t	st;
	vnode_t		*vn;
	u8		*buf;
	u32		size, bytes_read;
	int		ret;

	if (out_image != NULL) {
		*out_image = NULL;
	}
	ret = vfs_resolve_alt(altroot, path, &vn);
	if (ret != 0) {
		return (ret);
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
build_user_stack(process_t *proc, char **argv, int argc, char **envp, int envc,
    const auxv_desc_t *aux, u64 *out_rsp, u64 *out_argv, u64 *out_envp)
{
	u8 random[16];
	u64 *stack, *argv_ptrs, *envp_ptrs, *auxv;
	u64 sp, stack_min, execfn_addr, at_random_addr;
	u64 words, total;
	size_t execfn_len;
	int i;

	sp = USER_STACK_BASE & ~0xFULL;
	stack_min = USER_STACK_TOP;
	words = 1 + (u64)argc + 1 + (u64)envc + 1 + 2 * SPAWN_AUXV_COUNT;
	total = words * sizeof(*stack);
	stack = kmem_calloc(words, sizeof(*stack));
	if (stack == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	stack[0] = (u64)argc;
	argv_ptrs = stack + 1;
	envp_ptrs = argv_ptrs + argc + 1;
	auxv = envp_ptrs + envc + 1;

	for (i = envc - 1; i >= 0; i--) {
		size_t	len;

		len = strlen(envp[i]) + 1;
		if (sp < stack_min + len) {
			kmem_free(stack);
			return (-API_ERR_TOO_BIG);
		}
		sp -= len;
		if (copyout_process(proc, envp[i], (void *)sp, len) != 0) {
			goto fault;
		}
		envp_ptrs[i] = sp;
	}

	for (i = argc - 1; i >= 0; i--) {
		size_t	len;

		len = strlen(argv[i]) + 1;
		if (sp < stack_min + len) {
			kmem_free(stack);
			return (-API_ERR_TOO_BIG);
		}
		sp -= len;
		if (copyout_process(proc, argv[i], (void *)sp, len) != 0) {
			goto fault;
		}
		argv_ptrs[i] = sp;
	}

	execfn_len = strlen(aux->execfn) + 1;
	if (sp < stack_min + execfn_len) {
		kmem_free(stack);
		return (-API_ERR_TOO_BIG);
	}
	sp -= execfn_len;
	if (copyout_process(proc, aux->execfn, (void *)sp, execfn_len) != 0) {
		goto fault;
	}
	execfn_addr = sp;

	sp &= ~0xFULL;
	if (sp < stack_min + 16) {
		kmem_free(stack);
		return (-API_ERR_TOO_BIG);
	}
	sp -= 16;
	at_random_addr = sp;
	if (crypto_rng_bytes(random, sizeof(random)) != 0) {
		memset(random, 0, sizeof(random));
	}
	if (copyout_process(proc, random, (void *)sp, sizeof(random)) != 0) {
		goto fault;
	}

	sp &= ~0xFULL;

	if (sp < stack_min + total + 8) {
		kmem_free(stack);
		return (-API_ERR_TOO_BIG);
	}
	/* ELF process entry requires RSP % 16 == 0, rather than a call frame. */
	if (((sp - total) & 0xFULL) != 0) {
		sp -= 8;
	}

	auxv[0] = AT_PHDR;
	auxv[1] = aux->at_phdr;
	auxv[2] = AT_PHENT;
	auxv[3] = aux->at_phent;
	auxv[4] = AT_PHNUM;
	auxv[5] = aux->at_phnum;
	auxv[6] = AT_ENTRY;
	auxv[7] = aux->at_entry;
	auxv[8] = AT_BASE;
	auxv[9] = aux->at_base;
	auxv[10] = AT_PAGESZ;
	auxv[11] = aux->at_pagesz;
	auxv[12] = AT_RANDOM;
	auxv[13] = at_random_addr;
	auxv[14] = AT_UID;
	auxv[15] = aux->at_uid;
	auxv[16] = AT_EUID;
	auxv[17] = aux->at_euid;
	auxv[18] = AT_GID;
	auxv[19] = aux->at_gid;
	auxv[20] = AT_EGID;
	auxv[21] = aux->at_egid;
	auxv[22] = AT_SECURE;
	auxv[23] = aux->at_secure;
	auxv[24] = AT_EXECFN;
	auxv[25] = execfn_addr;
	auxv[26] = AT_NULL;
	auxv[27] = 0;

	sp -= total;
	if (copyout_process(proc, stack, (void *)sp, (size_t)total) != 0) {
		goto fault;
	}
	*out_rsp = sp;
	*out_argv = sp + sizeof(*stack);
	*out_envp = *out_argv + ((u64)argc + 1) * sizeof(*stack);
	kmem_free(stack);
	return (0);
fault:
	kmem_free(stack);
	return (-API_ERR_BAD_ADDR);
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
	if (copyin(uargs, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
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
	    (u32)argc, &image, NULL);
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
		const char *altroot;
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

		altroot = NULL;
		if (child_personality == PERSONALITY_POSIX &&
		    strcmp(interp_path, "/usr/lib/drld") != 0) {
			altroot = POSIX_EMUL_PATH;
		}
		interp_buf = NULL;
		interp_size = 0;
		/* VFS reads may sleep and resume with the parent's CR3. */
		pmap_load(old_cr3);
		ierr = read_file_into_buffer(interp_path, &interp_buf,
		    &interp_size, NULL, 0, NULL, altroot);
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
	err = build_user_stack(child, kargv, argc, kenvp, envc, &aux, &new_rsp,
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
