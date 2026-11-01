/* !DEFINES!

$define %func sysfs_acpi_read as function with args identity, buffer, count, offset
$define %func sysfs_dmi_read as function with args identity, buffer, count, offset
$define %func sysfs_dmi_show as function with args identity, attr, buffer, size
$define %func sysfs_efi_show as function with args identity, attr, buffer, size
$define %func sysfs_build_firmware as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_build_firmware
$space %internal sysfs_acpi_read, sysfs_dmi_read, sysfs_dmi_show, sysfs_efi_show

*/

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

#include <kernel/drivers/fs/posix/sysfs/internal.h>
#include <kernel/drivers/firmware/firmware.h>
#include <kernel/drivers/acpi/acpi.h>
#include <kernel/api/errno.h>
#include <mm/kmem.h>
#include <mm/vm/pmap.h>

#define DMI_FIELD(type, offset) (((type) << 8) | (offset))
#define DMI_UUID 0x10000
#define DMI_CHASSIS_TYPE 0x10001
#define DMI_BIOS_RELEASE 0x10002
#define EFI_SIZE 0x20000
#define EFI_SYSTAB 0x20001

static int
sysfs_acpi_read(u64 identity, void *buf, u64 count, u64 offset)
{
	acpi_sdt_header_t *table, *candidate;
	const void *auxiliary;
	u32 i;

	table = NULL;
	for (i = 0; i < acpi_table_count(); i++) {
		candidate = acpi_table_get(i);
		if ((u64)candidate == identity) {
			table = candidate;
			break;
		}
	}
	if (table == NULL) {
		u32 length;

		auxiliary = acpi_fadt_table("DSDT", &length);
		if ((u64)auxiliary != identity) {
			auxiliary = acpi_fadt_table("FACS", &length);
		}
		if (auxiliary == NULL || (u64)auxiliary != identity) {
			return (-API_ERR_NODEV);
		}
		if (offset >= length) {
			return (0);
		}
		if (count > length - offset) {
			count = length - offset;
		}
		memcpy(buf, (const u8 *)auxiliary + offset, count);
		return ((int)count);
	}
	if (offset >= table->length) {
		return (0);
	}
	if (count > table->length - offset) {
		count = table->length - offset;
	}
	memcpy(buf, (const u8 *)table + offset, count);
	return ((int)count);
}

static int
sysfs_dmi_read(u64 identity, void *buf, u64 count, u64 offset)
{
	const fw_desc_t *fw;
	const u8 *data;
	u64 length;

	fw = fw_desc();
	if (fw == NULL || (fw->caps & FW_CAP_SMBIOS) == 0) {
		return (-API_ERR_NODEV);
	}
	if (identity == 1) {
		data = pmap_direct_map(fw->smbios.table,
		    fw->smbios.table_length);
		length = fw->smbios.table_length;
	} else {
		data = pmap_direct_map(fw->smbios.entry, 64);
		length = data != NULL && memcmp(data, "_SM3_", 5) == 0 ?
		    data[6] : (data != NULL ? data[5] : 0);
	}
	if (data == NULL) {
		return (-API_ERR_NODEV);
	}
	if (offset >= length) {
		return (0);
	}
	if (count > length - offset) {
		count = length - offset;
	}
	memcpy(buf, data + offset, count);
	return ((int)count);
}

static int
sysfs_dmi_show(u64 identity, u32 attr, char *buf, size_t size)
{
	const fw_desc_t *fw;
	const u8 *record, *uuid;
	char text[256];
	int length, modern;

	(void)identity;
	fw = fw_desc();
	if (fw == NULL || (fw->caps & FW_CAP_SMBIOS) == 0) {
		return (-API_ERR_NODEV);
	}
	if (attr < DMI_UUID) {
		length = fw_smbios_read_string(&fw->smbios, attr >> 8, 0,
		    attr & 255, text, sizeof(text));
		return (length < 0 ? -API_ERR_NOT_FOUND :
		    sysfs_format(buf, size, "%s\n", text));
	}
	if (attr == DMI_UUID) {
		record = fw_smbios_record(&fw->smbios, 1, 0);
		if (record == NULL || record[1] < 24) {
			return (-API_ERR_NOT_FOUND);
		}
		uuid = record + 8;
		modern = fw->smbios.major > 2 ||
		    (fw->smbios.major == 2 && fw->smbios.minor >= 6);
		if (modern) {
			return (sysfs_format(buf, size,
			    "%02x%02x%02x%02x-%02x%02x-%02x%02x-"
			    "%02x%02x-%02x%02x%02x%02x%02x%02x\n",
			    uuid[3], uuid[2], uuid[1], uuid[0], uuid[5], uuid[4],
			    uuid[7], uuid[6], uuid[8], uuid[9], uuid[10],
			    uuid[11], uuid[12], uuid[13], uuid[14], uuid[15]));
		}
		return (sysfs_format(buf, size,
		    "%02x%02x%02x%02x-%02x%02x-%02x%02x-"
		    "%02x%02x-%02x%02x%02x%02x%02x%02x\n",
		    uuid[0], uuid[1], uuid[2], uuid[3], uuid[4], uuid[5],
		    uuid[6], uuid[7], uuid[8], uuid[9], uuid[10],
		    uuid[11], uuid[12], uuid[13], uuid[14], uuid[15]));
	}
	if (attr == DMI_CHASSIS_TYPE) {
		record = fw_smbios_record(&fw->smbios, 3, 0);
		if (record == NULL || record[1] < 6) {
			return (-API_ERR_NOT_FOUND);
		}
		return (sysfs_format(buf, size, "%u\n", record[5] & 127));
	}
	record = fw_smbios_record(&fw->smbios, 0, 0);
	if (record == NULL || record[1] < 22 || record[20] == 255 ||
	    record[21] == 255) {
		return (-API_ERR_NOT_FOUND);
	}
	return (sysfs_format(buf, size, "%u.%u\n", record[20], record[21]));
}

static int
sysfs_efi_show(u64 identity, u32 attr, char *buf, size_t size)
{
	const fw_desc_t *fw;
	size_t used;
	int length;

	(void)identity;
	fw = fw_desc();
	if (fw == NULL || fw->origin != FW_ORIGIN_UEFI) {
		return (-API_ERR_NODEV);
	}
	if (attr == EFI_SIZE) {
		return (sysfs_format(buf, size, "64\n"));
	}
	used = 0;
	if (fw->acpi_rsdp != 0) {
		length = sysfs_format(buf, size, "%s=0x%llx\n",
		    acpi_get_revision() >= 2 ?
		    "ACPI20" : "ACPI", fw->acpi_rsdp);
		if (length < 0) {
			return (length);
		}
		used += length;
	}
	if (fw->smbios.entry != 0) {
		length = sysfs_format(buf + used, size - used, "%s=0x%llx\n",
		    fw->smbios.major >= 3 ? "SMBIOS3" : "SMBIOS", fw->smbios.entry);
		if (length < 0) {
			return (length);
		}
		used += length;
	}
	return ((int)used);
}

#define DMIATTR(name, type, offset, mode) \
	{ name, DMI_FIELD(type, offset), mode, sysfs_dmi_show, NULL }
static const sysfs_attribute_t dmi_attributes[] = {
	DMIATTR("bios_vendor", 0, 4, 0444), DMIATTR("bios_version", 0, 5, 0444),
	DMIATTR("bios_date", 0, 8, 0444), DMIATTR("sys_vendor", 1, 4, 0444),
	DMIATTR("product_name", 1, 5, 0444), DMIATTR("product_version", 1, 6, 0444),
	DMIATTR("product_serial", 1, 7, 0400), DMIATTR("product_sku", 1, 25, 0444),
	DMIATTR("product_family", 1, 26, 0444), DMIATTR("board_vendor", 2, 4, 0444),
	DMIATTR("board_name", 2, 5, 0444), DMIATTR("board_version", 2, 6, 0444),
	DMIATTR("board_serial", 2, 7, 0400), DMIATTR("board_asset_tag", 2, 8, 0400),
	DMIATTR("chassis_vendor", 3, 4, 0444), DMIATTR("chassis_version", 3, 6, 0444),
	DMIATTR("chassis_serial", 3, 7, 0400),
	DMIATTR("chassis_asset_tag", 3, 8, 0400),
	{ "product_uuid", DMI_UUID, 0400, sysfs_dmi_show, NULL },
	{ "chassis_type", DMI_CHASSIS_TYPE, 0444, sysfs_dmi_show, NULL },
	{ "bios_release", DMI_BIOS_RELEASE, 0444, sysfs_dmi_show, NULL }
};
static const sysfs_attribute_t efi_attributes[] = {
	{ "fw_platform_size", EFI_SIZE, 0444, sysfs_efi_show, NULL },
	{ "systab", EFI_SYSTAB, 0444, sysfs_efi_show, NULL }
};

void
sysfs_build_firmware(sysfs_catalog_t *catalog)
{
	const fw_desc_t *fw;
	acpi_sdt_header_t *table, *prior;
	const u8 *entry;
	const void *auxiliary;
	char path[128], signature[5], text[256];
	u32 i, j, ordinal, total, length, cursor;
	int valid;

	fw = fw_desc();
	if (acpi_is_initialized()) {
		sysfs_directory(catalog, "/firmware/acpi/tables", 0);
		sysfs_directory(catalog, "/firmware/acpi/tables/dynamic", 0);
		for (i = 0; i < acpi_table_count(); i++) {
			table = acpi_table_get(i);
			if (table == NULL || table->length < sizeof(*table) ||
			    acpi_validate_checksum(table) != 0) {
				continue;
			}
			valid = 1;
			for (j = 0; j < 4; j++) {
				valid &= table->signature[j] >= '0' &&
				    table->signature[j] <= 'Z' && table->signature[j] != '/';
			}
			if (!valid) {
				continue;
			}
			memcpy(signature, table->signature, 4);
			signature[4] = '\0';
			ordinal = 0;
			total = 0;
			for (j = 0; j < acpi_table_count(); j++) {
				prior = acpi_table_get(j);
				if (prior != NULL && memcmp(prior->signature, signature, 4) == 0) {
					total++;
					ordinal += j < i;
				}
			}
			if (total == 1) {
				sysfs_format(path, sizeof(path), "/firmware/acpi/tables/%s", signature);
			} else {
				sysfs_format(path, sizeof(path), "/firmware/acpi/tables/%s%u",
				    signature, ordinal + 1);
			}
			sysfs_binary(catalog, path, (u64)table, table->length,
			    0400, sysfs_acpi_read);
		}
		auxiliary = acpi_fadt_table("DSDT", &length);
		cursor = 0;
		if (auxiliary != NULL && acpi_table_next("DSDT", &cursor) == NULL &&
		    length >= sizeof(acpi_sdt_header_t) &&
		    acpi_validate_checksum((acpi_sdt_header_t *)auxiliary) == 0) {
			sysfs_binary(catalog, "/firmware/acpi/tables/DSDT",
			    (u64)auxiliary, length, 0400, sysfs_acpi_read);
		}
		auxiliary = acpi_fadt_table("FACS", &length);
		cursor = 0;
		if (auxiliary != NULL && acpi_table_next("FACS", &cursor) == NULL) {
			sysfs_binary(catalog, "/firmware/acpi/tables/FACS",
			    (u64)auxiliary, length, 0400, sysfs_acpi_read);
		}
	}
	if (fw != NULL && (fw->caps & FW_CAP_SMBIOS)) {
		sysfs_directory(catalog, "/devices/virtual/dmi/id", 0);
		sysfs_directory(catalog, "/class/dmi", 0);
		sysfs_symlink(catalog, "/class/dmi/id", "/devices/virtual/dmi/id");
		sysfs_symlink(catalog, "/devices/virtual/dmi/id/subsystem", "/class/dmi");
		for (i = 0; i < SYSFS_COUNT(dmi_attributes); i++) {
			if (sysfs_dmi_show(0, dmi_attributes[i].id, text, sizeof(text)) >= 0) {
				sysfs_attributes(catalog, "/devices/virtual/dmi/id", 0,
				    &dmi_attributes[i], 1);
			}
		}
		sysfs_binary(catalog, "/firmware/dmi/tables/DMI", 1,
		    fw->smbios.table_length, 0400, sysfs_dmi_read);
		entry = pmap_direct_map(fw->smbios.entry, 64);
		if (entry != NULL) {
			sysfs_binary(catalog, "/firmware/dmi/tables/smbios_entry_point", 2,
			    memcmp(entry, "_SM3_", 5) == 0 ? entry[6] : entry[5],
			    0400, sysfs_dmi_read);
		}
	}
	if (fw != NULL && fw->origin == FW_ORIGIN_UEFI) {
		sysfs_attributes(catalog, "/firmware/efi", 0,
		    efi_attributes, SYSFS_COUNT(efi_attributes));
	}
}

