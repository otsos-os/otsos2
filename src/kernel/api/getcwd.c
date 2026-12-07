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

#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/api/api.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>

int
api_fs_getcwd(char *buf, u32 size)
{
	char	kpath[API_FS_PATH_MAX];
	u32	length;
	int	ret;

	if (!buf || size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!is_user_address(buf, size)) {
		return (-API_ERR_BAD_ADDR);
	}

	ret = vfs_getcwd(kpath, sizeof(kpath));
	if (ret != 0) {
		return (ret);
	}

	length = (u32)strlen(kpath) + 1;
	if (length > size) {
		return (-API_ERR_TOO_BIG);
	}
	return (copyout(kpath, buf, length) == 0 ? 0 :
	    -API_ERR_BAD_ADDR);
}
