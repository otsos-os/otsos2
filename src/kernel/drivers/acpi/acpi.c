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

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type acpi_rsdp_v1_t as packed struct with RSDP v1 fields
$define %type acpi_rsdp_v2_t as packed struct extending v1 with XSDT addr
$define %type acpi_sdt_header_t as packed struct with common SDT header
$define %type acpi_rsdt_t as packed struct with RSDT header and entries
$define %type acpi_xsdt_t as packed struct with XSDT header and entries
$define %type acpi_fadt_t as packed struct with FADT fields
$define %type acpi_madt_t as packed struct with MADT header

$define %func validate_checksum as function with args const void *, u32
$define %func acpi_validate_checksum as function with args acpi_sdt_header_t *
$define %func sig_match as function with args const char *, const char *
$define %func validate_rsdp as function with args acpi_rsdp_v1_t *
$define %func parse_root as function with args acpi_sdt_header_t *, u32
$define %func acpi_init_from_rsdp as function with args void *
$define %func acpi_init_from_firmware as function with args void
$define %func acpi_table_count as function with args void
$define %func acpi_table_get as function with args u32
$define %func acpi_table_next as function with args const char *, u32 *
$define %func acpi_fadt_table as function with args const char *, u32 *
$define %func acpi_get_fadt as function with args void
$define %func acpi_get_madt as function with args void
$define %func acpi_is_initialized as function with args void
$define %func acpi_get_revision as function with args void

*/

/* !SPACE!

$space %internal validate_checksum, sig_match, validate_rsdp
$space %internal parse_root
$space %export acpi_validate_checksum, acpi_init_from_rsdp
$space %export acpi_init_from_firmware
$space %export acpi_table_count, acpi_table_get, acpi_table_next
$space %export acpi_fadt_table
$space %export acpi_get_fadt, acpi_get_madt
$space %export acpi_is_initialized, acpi_get_revision

*/

#include <kernel/drivers/acpi/acpi.h>
#include <kernel/drivers/firmware/firmware.h>
#include <kernel/panic.h>
#include <mm/vm/pmap.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

static int			g_acpi_initialized;
static int			g_acpi_revision;
static acpi_rsdt_t		*g_rsdt;
static acpi_xsdt_t		*g_xsdt;
static acpi_fadt_t		*g_fadt;
static acpi_madt_t		*g_madt;

static int
validate_checksum(const void *ptr, u32 length)
{
	const u8	*bytes;
	u8		sum;
	u32		i;

	bytes = (const u8 *)ptr;
	sum = 0;
	for (i = 0; i < length; i++) {
		sum += bytes[i];
	}
	return (sum == 0) ? 0 : -1;
}

int
acpi_validate_checksum(acpi_sdt_header_t *header)
{
	if (!header) {
		return (-1);
	}
	return (validate_checksum(header, header->length));
}

static int
sig_match(const char *a, const char *b)
{
	return (a[0] == b[0] && a[1] == b[1] &&
	    a[2] == b[2] && a[3] == b[3]);
}

static int
validate_rsdp(acpi_rsdp_v1_t *rsdp)
{
	const char	*expected;
	int		i;

	expected = "RSD PTR ";
	for (i = 0; i < 8; i++) {
		if (rsdp->signature[i] != expected[i]) {
			return (-1);
		}
	}

	if (validate_checksum(rsdp, 20) != 0) {
		panic("[ACPI] RSDP v1 checksum failed\n");
		return (-1);
	}

	if (rsdp->revision >= 2) {
		acpi_rsdp_v2_t	*rsdp2;

		rsdp2 = (acpi_rsdp_v2_t *)rsdp;
		if (validate_checksum(rsdp2, rsdp2->length) != 0) {
			panic("[ACPI] RSDP v2 extended checksum "
			    "failed\n");
			return (-1);
		}
	}

	return (0);
}

static int
parse_root(acpi_sdt_header_t *root, u32 entry_size)
{
	acpi_sdt_header_t	*sdt;
	u32			num_entries, i;

	if (root == NULL || root->length < sizeof(*root) ||
	    pmap_direct_map((u64)root - DMAP_BASE, root->length) == NULL) {
		return (-1);
	}

	if (acpi_validate_checksum(root) != 0) {
		panic("[ACPI] %.4s checksum failed\n", root->signature);
		return (-1);
	}

	if (entry_size == 8) {
		g_xsdt = (acpi_xsdt_t *)root;
	} else {
		g_rsdt = (acpi_rsdt_t *)root;
	}
	num_entries = acpi_table_count();
	drivers_log("[ACPI] %.4s has %u entries\n", root->signature,
	    num_entries);

	for (i = 0; i < num_entries; i++) {
		sdt = acpi_table_get(i);
		if (!sdt) {
			continue;
		}

		drivers_log("[ACPI]   table: %c%c%c%c  len=%u\n",
		    sdt->signature[0], sdt->signature[1],
		    sdt->signature[2], sdt->signature[3],
		    sdt->length);

		if (sig_match(sdt->signature, "FACP")) {
			g_fadt = (acpi_fadt_t *)sdt;
		} else if (sig_match(sdt->signature, "APIC")) {
			g_madt = (acpi_madt_t *)sdt;
		}
	}
	return (0);
}

int
acpi_init_from_rsdp(void *rsdp_ptr)
{
	acpi_sdt_header_t *root;
	acpi_rsdp_v1_t	*rsdp;
	u32		entry_size;

	rsdp = (acpi_rsdp_v1_t *)rsdp_ptr;
	if (rsdp == NULL) {
		return (-1);
	}

	if (validate_rsdp(rsdp) != 0) {
		panic("[ACPI] invalid RSDP at %p\n", rsdp_ptr);
		return (-1);
	}

	g_acpi_revision = rsdp->revision;
	g_acpi_initialized = 0;
	g_rsdt = NULL;
	g_xsdt = NULL;
	g_fadt = NULL;
	g_madt = NULL;

	drivers_log("[ACPI] RSDP found at %p, revision %u, "
	    "OEM: %.6s\n", rsdp_ptr, rsdp->revision, rsdp->oem_id);

	if (rsdp->revision >= 2) {
		acpi_rsdp_v2_t	*rsdp2;

		rsdp2 = (acpi_rsdp_v2_t *)rsdp;
		if (rsdp2->xsdt_address) {
			root = pmap_direct_map(
			    rsdp2->xsdt_address, sizeof(*root));
			entry_size = 8;
			drivers_log("[ACPI] using XSDT at %p\n",
			    (void *)rsdp2->xsdt_address);
		} else {
			root = pmap_direct_map(
			    rsdp->rsdt_address, sizeof(*root));
			entry_size = 4;
			drivers_log("[ACPI] XSDT null, using RSDT "
			    "at %p\n",
			    (void *)(u64)rsdp->rsdt_address);
		}
	} else {
		root = pmap_direct_map(
		    rsdp->rsdt_address, sizeof(*root));
		entry_size = 4;
		drivers_log("[ACPI] using RSDT at %p\n",
		    (void *)(u64)rsdp->rsdt_address);
	}
	if (parse_root(root, entry_size) != 0) {
		return (-1);
	}

	if (g_fadt) {
		drivers_log("[ACPI] FADT found: SCI int=%u, "
		    "PM1a=0x%x, SMI cmd=0x%x\n",
		    g_fadt->sci_interrupt,
		    g_fadt->pm1a_control_block,
		    g_fadt->smi_command_port);
	}

	if (g_madt) {
		drivers_log("[ACPI] MADT found: local APIC at "
		    "0x%x, flags=0x%x\n",
		    g_madt->local_apic_address, g_madt->flags);
	}

	g_acpi_initialized = 1;
	return (0);
}

int
acpi_init_from_firmware(void)
{
	const fw_desc_t	*fw;

	fw = fw_desc();
	if (fw == NULL || fw->acpi_rsdp == 0) {
		panic("[ACPI] no RSDP from firmware\n");
		return (-1);
	}
	return (acpi_init_from_rsdp(pmap_direct_map(fw->acpi_rsdp,
	    sizeof(acpi_rsdp_v2_t))));
}

u32
acpi_table_count(void)
{
	if (g_xsdt != NULL) {
		return ((g_xsdt->header.length -
		    sizeof(acpi_sdt_header_t)) / 8);
	}
	if (g_rsdt != NULL) {
		return ((g_rsdt->header.length -
		    sizeof(acpi_sdt_header_t)) / 4);
	}
	return (0);
}

acpi_sdt_header_t *
acpi_table_get(u32 index)
{
	acpi_sdt_header_t *table;
	u64 address;

	if (index >= acpi_table_count()) {
		return (NULL);
	}
	if (g_xsdt != NULL) {
		address = g_xsdt->entries[index];
	} else {
		address = g_rsdt->entries[index];
	}
	table = pmap_direct_map(address, sizeof(*table));
	if (table == NULL || table->length < sizeof(*table)) {
		return (NULL);
	}
	return (pmap_direct_map(address, table->length));
}

const void *
acpi_fadt_table(const char *signature, u32 *length)
{
	acpi_fadt_t *fadt;
	const u8 *table;
	u64 address;
	size_t extended;
	u32 legacy, table_length;

	fadt = acpi_get_fadt();
	if (fadt == NULL || signature == NULL || length == NULL) {
		return (NULL);
	}
	if (memcmp(signature, "DSDT", 4) == 0) {
		extended = __builtin_offsetof(acpi_fadt_t, x_dsdt);
		legacy = __builtin_offsetof(acpi_fadt_t, dsdt);
	} else if (memcmp(signature, "FACS", 4) == 0) {
		extended = __builtin_offsetof(acpi_fadt_t, x_firmware_ctrl);
		legacy = __builtin_offsetof(acpi_fadt_t, firmware_ctrl);
	} else {
		return (NULL);
	}
	address = 0;
	if (fadt->header.length >= extended + sizeof(address)) {
		memcpy(&address, (const u8 *)fadt + extended, sizeof(address));
	}
	if (address == 0 && fadt->header.length >= legacy + sizeof(u32)) {
		u32 address32;

		memcpy(&address32, (const u8 *)fadt + legacy, sizeof(address32));
		address = address32;
	}
	if (address == 0) {
		return (NULL);
	}
	table = pmap_direct_map(address, 8);
	if (table == NULL) {
		return (NULL);
	}
	if (memcmp(table, signature, 4) != 0) {
		return (NULL);
	}
	memcpy(&table_length, table + 4, sizeof(table_length));
	if (table_length < 8 ||
	    pmap_direct_map(address, table_length) == NULL) {
		return (NULL);
	}
	*length = table_length;
	return (table);
}

acpi_sdt_header_t *
acpi_table_next(const char *signature, u32 *cursor)
{
	acpi_sdt_header_t	*sdt;

	if (signature == NULL || cursor == NULL) {
		return (NULL);
	}
	while (*cursor < acpi_table_count()) {
		sdt = acpi_table_get((*cursor)++);
		if (sdt != NULL && sig_match(sdt->signature, signature)) {
			return (sdt);
		}
	}
	return (NULL);
}

acpi_fadt_t *
acpi_get_fadt(void)
{
	return (g_fadt);
}

acpi_madt_t *
acpi_get_madt(void)
{
	return (g_madt);
}

int
acpi_is_initialized(void)
{
	return (g_acpi_initialized);
}

int
acpi_get_revision(void)
{
	return (g_acpi_revision);
}
