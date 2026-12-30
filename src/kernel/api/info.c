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
#include <kernel/sysctl/sysctl.h>
#include <mlibc/mlibc.h>

void
api_info_fill(struct api_sysinfo *buf)
{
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

static int
identity_sample(void *data)
{
	api_info_fill(data);
	return (0);
}

static const struct ctl_field identity_fields[] = {
	CTL_FIELD(api_sysinfo, sysname,
	    "kern.ostype", SYSCTL_STRING, 0,
	    "Operating system"),
	CTL_FIELD(api_sysinfo, release,
	    "kern.osrelease", SYSCTL_STRING, 0,
	    "Release"),
	CTL_FIELD(api_sysinfo, version,
	    "kern.version", SYSCTL_STRING, 0,
	    "Build identifier"),
	CTL_FIELD(api_sysinfo, machine,
	    "hw.machine", SYSCTL_STRING, 0,
	    "Machine architecture"),
	CTL_FIELD(api_sysinfo, nodename,
	    "kern.hostname", SYSCTL_STRING, 0,
	    "Host name from SYSTEM.Os.NodeName"),
	CTL_FIELD(api_sysinfo, domainname,
	    "kern.domainname", SYSCTL_STRING, 0,
	    "Domain name from SYSTEM.Os.DomainName"),
};
CTL_SOURCE(identity_source, api_sysinfo, identity_fields,
    identity_sample, NULL);
