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
 * and/or other materials provided with the distribution.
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

#include <drm/drm.h>
#include <drm/auth.h>
#include <kernel/process.h>

#define DRM_BOOT_OWNER (~0ULL)
#define DRM_PID_OWNER (1ULL << 63)

static u64 g_master_owner;
static u64 g_kernel_owner;

u64
drm_auth_identity(void)
{
	process_t *process;

	process = process_current();
	if (process == NULL) {
		return (DRM_BOOT_OWNER);
	}
	return (process->entity != 0 ? process->entity
				     : DRM_PID_OWNER | process->pid);
}

void
drm_auth_init(void)
{
	__atomic_store_n(&g_master_owner, 0, __ATOMIC_RELEASE);
	__atomic_store_n(&g_kernel_owner, 0, __ATOMIC_RELEASE);
}

int
drm_auth_acquire(void)
{
	u64 expected, identity;

	identity = drm_auth_identity();
	expected = 0;
	if (!__atomic_compare_exchange_n(&g_master_owner, &expected, identity,
		    0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		return (DRM_ERR_BUSY);
	}
	return (DRM_OK);
}

int
drm_auth_release(void)
{
	u64 expected;

	expected = drm_auth_identity();
	if (!__atomic_compare_exchange_n(&g_master_owner, &expected, 0, 0,
		    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		return (expected == 0 ? DRM_OK : DRM_ERR_PERM);
	}
	return (DRM_OK);
}

int
drm_auth_is_master(void)
{
	process_t *process;
	u64 identity, master, kernel;

	identity = drm_auth_identity();
	master = __atomic_load_n(&g_master_owner, __ATOMIC_ACQUIRE);
	kernel = __atomic_load_n(&g_kernel_owner, __ATOMIC_ACQUIRE);
	if (kernel != 0) {
		return (kernel == identity);
	}
	if (master != 0) {
		return (master == identity);
	}
	/* The native ABI has no master-acquire syscall; root may take scanout. */
	process = process_current();
	return (process == NULL || proc_has_privilege(process));
}

int
drm_auth_kernel_acquire(u64 owner)
{
	u64 expected;

	if (owner == 0 || owner != drm_auth_identity()) {
		return (DRM_ERR_INVAL);
	}
	expected = 0;
	if (!__atomic_compare_exchange_n(&g_kernel_owner, &expected, owner, 0,
		    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		return (DRM_ERR_BUSY);
	}
	return (DRM_OK);
}

int
drm_auth_kernel_release(u64 owner)
{
	u64 expected;

	expected = owner;
	if (owner == 0 ||
		!__atomic_compare_exchange_n(&g_kernel_owner, &expected, 0, 0,
			__ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		return (DRM_ERR_PERM);
	}
	return (DRM_OK);
}

int
drm_auth_kernel_is_owner(u64 owner)
{
	return (owner != 0 &&
		owner == __atomic_load_n(&g_kernel_owner, __ATOMIC_ACQUIRE));
}

int
drm_auth_kernel_is_held(void)
{
	return (__atomic_load_n(&g_kernel_owner, __ATOMIC_ACQUIRE) != 0);
}
