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

#include <kernel/api/api.h>
#include <kernel/cm/cm.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>

void api_info_fill(struct api_sysinfo *buf) {
  memset(buf, 0, sizeof(struct api_sysinfo));
  cm_get_string_default(0, "SYSTEM", "Os", "SysName",
    buf->sysname, sizeof(buf->sysname), "otsos2");
  cm_get_string_default(0, "SYSTEM", "Os", "NodeName",
    buf->nodename, sizeof(buf->nodename), "localhost");
  cm_get_string_default(0, "SYSTEM", "Os", "Release",
    buf->release, sizeof(buf->release), "0.0.0");
  cm_get_string_default(0, "SYSTEM", "Os", "Version",
    buf->version, sizeof(buf->version), "unknown");
  cm_get_string_default(0, "SYSTEM", "Os", "Machine",
    buf->machine, sizeof(buf->machine), "x86_64");
  cm_get_string_default(0, "SYSTEM", "Os", "DomainName",
    buf->domainname, sizeof(buf->domainname), "localdomain");
}

int
api_info(struct api_sysinfo *buf)
{
	struct api_sysinfo info;

	api_info_fill(&info);
	return (copyout(&info, buf, sizeof(info)) == 0 ?
	    0 : -API_ERR_BAD_ADDR);
}
