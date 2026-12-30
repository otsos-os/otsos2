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

/* !DEFINES!

$define %type firmware_values as pointer-free firmware metadata
$define %func sample_firmware as function with args void *

*/

/* !SPACE!

$space %internal sample_firmware

*/

#include <kernel/api/firmware_abi.h>
#include <kernel/drivers/firmware/firmware.h>
#include <kernel/sysctl/sysctl.h>

_Static_assert((int)FW_ORIGIN_UNKNOWN == API_FW_ORIGIN_UNKNOWN,
    "firmware ABI mismatch");
_Static_assert((int)FW_ORIGIN_BIOS == API_FW_ORIGIN_BIOS,
    "firmware ABI mismatch");
_Static_assert((int)FW_ORIGIN_UEFI == API_FW_ORIGIN_UEFI,
    "firmware ABI mismatch");
_Static_assert(FW_CAP_ACPI == API_FW_CAP_ACPI,
    "firmware ABI mismatch");
_Static_assert(FW_CAP_SMBIOS == API_FW_CAP_SMBIOS,
    "firmware ABI mismatch");
_Static_assert(FW_CAP_EFI_SYSTAB == API_FW_CAP_EFI_SYSTAB,
    "firmware ABI mismatch");

struct firmware_values {
	char vendor[FW_VENDOR_MAX];
	u64 rsdp, system_table, entry, table;
	u32 origin, caps, revision, length, structures, major, minor;
};

static int
sample_firmware(void *data)
{
	struct firmware_values *out;
	const fw_desc_t *fw;

	out = data;
	fw = fw_desc();
	if (!fw) {
		return (-API_ERR_NO_DEVICE);
	}
	out->origin = fw->origin;
	out->caps = fw->caps;
	out->rsdp = fw->acpi_rsdp;
	out->system_table = fw->efi.system_table;
	out->revision = fw->efi.revision;
	out->entry = fw->smbios.entry;
	out->table = fw->smbios.table;
	out->length = fw->smbios.table_length;
	out->structures = fw->smbios.structures;
	out->major = fw->smbios.major;
	out->minor = fw->smbios.minor;
	strncpy(out->vendor, fw->vendor, sizeof(out->vendor) - 1);
	return (0);
}

static const struct ctl_field firmware_fields[] = {
	CTL_FIELD(firmware_values, origin,
	    "hw.firmware.origin", SYSCTL_U32, 0,
	    "Boot firmware (1 BIOS, 2 UEFI)"),
	CTL_FIELD(firmware_values, vendor,
	    "hw.firmware.vendor", SYSCTL_STRING, 0,
	    "Firmware vendor"),
	CTL_FIELD(firmware_values, caps,
	    "hw.firmware.caps", SYSCTL_U32, 0,
	    "Available tables (ACPI 1, SMBIOS 2, EFI 4)"),
	CTL_FIELD(firmware_values, revision,
	    "hw.firmware.efi.revision", SYSCTL_U32, 0,
	    "EFI revision"),
	CTL_FIELD(firmware_values, system_table,
	    "hw.firmware.efi.system_table", SYSCTL_U64, SYSCTL_PRIV,
	    "EFI system table physical address"),
	CTL_FIELD(firmware_values, rsdp,
	    "hw.firmware.acpi.rsdp", SYSCTL_U64, SYSCTL_PRIV,
	    "ACPI root physical address"),
	CTL_FIELD(firmware_values, entry,
	    "hw.firmware.smbios.entry", SYSCTL_U64, SYSCTL_PRIV,
	    "SMBIOS entry point physical address"),
	CTL_FIELD(firmware_values, table,
	    "hw.firmware.smbios.table", SYSCTL_U64, SYSCTL_PRIV,
	    "SMBIOS table physical address"),
	CTL_FIELD(firmware_values, length,
	    "hw.firmware.smbios.length", SYSCTL_U32, 0,
	    "Table length in bytes"),
	CTL_FIELD(firmware_values, structures,
	    "hw.firmware.smbios.structures", SYSCTL_U32, 0,
	    "Structure count"),
	CTL_FIELD(firmware_values, major,
	    "hw.firmware.smbios.major", SYSCTL_U32, 0,
	    "Major version"),
	CTL_FIELD(firmware_values, minor,
	    "hw.firmware.smbios.minor", SYSCTL_U32, 0,
	    "Minor version"),
};
CTL_SOURCE(firmware_source, firmware_values, firmware_fields,
    sample_firmware, NULL);
