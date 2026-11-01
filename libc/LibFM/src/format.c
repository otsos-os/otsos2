/* !DEFINES!

$define %func fm_civil_from_days as procedure with args int64_t, int *, int *,
    int *
$define %func fm_format_size as procedure with args char *, size_t, uint64_t
$define %func fm_format_time as procedure with args char *, size_t, int64_t,
    int64_t
$define %func fm_type_label as function with args const fm_entry_t *
$define %func fm_icon_kind as function with args const fm_entry_t *

*/

/* !SPACE!

$space %export fm_format_size, fm_format_time, fm_type_label, fm_icon_kind
$space %internal fm_civil_from_days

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
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "fm_internal.h"

#include <stdio.h>
#include <string.h>

static void
fm_civil_from_days(int64_t days, int *out_year, int *out_month, int *out_day)
{
	int64_t era, yoe, doy, mp, year;
	int64_t doe;
	int month, day;

	days += 719468;
	era = (days >= 0 ? days : days - 146096) / 146097;
	doe = days - era * 146097;
	yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	year = yoe + era * 400;
	doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	mp = (5 * doy + 2) / 153;
	day = (int)(doy - (153 * mp + 2) / 5 + 1);
	month = (int)(mp + (mp < 10 ? 3 : -9));
	year += (month <= 2);
	*out_year = (int)year;
	*out_month = month;
	*out_day = day;
}

void
fm_format_size(char *out, size_t cap, uint64_t bytes)
{
	static const char *units[] = { "B", "KB", "MB", "GB" };
	uint64_t value;
	uint32_t whole, fraction;
	int unit;

	if (out == NULL || cap == 0) {
		return;
	}
	value = bytes;
	unit = 0;
	while (value >= 1024 && unit < 3) {
		value /= 1024;
		unit++;
	}
	if (unit == 0) {
		(void)snprintf(out, cap, "%llu B", (unsigned long long)value);
		return;
	}
	whole = (uint32_t)value;
	if (unit == 1) {
		fraction = (uint32_t)((bytes % 1024) * 10 / 1024);
	} else if (unit == 2) {
		fraction = (uint32_t)((bytes / 1024 % 1024) * 10 / 1024);
	} else {
		fraction =
		    (uint32_t)((bytes / (1024 * 1024) % 1024) * 10 / 1024);
	}
	(void)snprintf(out, cap, "%u.%u %s", whole, fraction, units[unit]);
}

void
fm_format_time(char *out, size_t cap, int64_t when, int64_t tz)
{
	int64_t seconds, days, rem;
	int year, month, day;
	int hour, minute;

	if (out == NULL || cap == 0) {
		return;
	}
	if (when <= 0) {
		(void)snprintf(out, cap, "--");
		return;
	}
	seconds = when + tz;
	days = seconds / 86400;
	rem = seconds % 86400;
	if (rem < 0) {
		rem += 86400;
		days--;
	}
	fm_civil_from_days(days, &year, &month, &day);
	hour = (int)(rem / 3600);
	minute = (int)((rem / 60) % 60);
	(void)snprintf(out, cap, "%04d-%02d-%02d %02d:%02d", year, month, day,
	    hour, minute);
}

fm_icon_kind_t
fm_icon_kind(const fm_entry_t *entry)
{
	if (entry == NULL) {
		return (FM_ICON_FILE);
	}
	if (entry->type == API_FS_TYPE_DIR) {
		return (FM_ICON_FOLDER);
	}
	if (entry->type != API_FS_TYPE_REG) {
		return (FM_ICON_FILE);
	}
	if ((entry->mode & 0111) != 0) {
		return (FM_ICON_EXEC);
	}
	if (fm_path_ext_eq(entry->name, "png") ||
	    fm_path_ext_eq(entry->name, "jpg") ||
	    fm_path_ext_eq(entry->name, "jpeg") ||
	    fm_path_ext_eq(entry->name, "svg") ||
	    fm_path_ext_eq(entry->name, "gif") ||
	    fm_path_ext_eq(entry->name, "bmp") ||
	    fm_path_ext_eq(entry->name, "ico")) {
		return (FM_ICON_IMAGE);
	}
	if (fm_path_ext_eq(entry->name, "wav") ||
	    fm_path_ext_eq(entry->name, "mp3") ||
	    fm_path_ext_eq(entry->name, "ogg") ||
	    fm_path_ext_eq(entry->name, "flac")) {
		return (FM_ICON_AUDIO);
	}
	if (fm_path_ext_eq(entry->name, "zip") ||
	    fm_path_ext_eq(entry->name, "tar") ||
	    fm_path_ext_eq(entry->name, "gz") ||
	    fm_path_ext_eq(entry->name, "kofo") ||
	    fm_path_ext_eq(entry->name, "ko")) {
		return (FM_ICON_ARCHIVE);
	}
	if (fm_path_ext_eq(entry->name, "txt") ||
	    fm_path_ext_eq(entry->name, "md") ||
	    fm_path_ext_eq(entry->name, "log") ||
	    fm_path_ext_eq(entry->name, "conf") ||
	    fm_path_ext_eq(entry->name, "hive") ||
	    fm_path_ext_eq(entry->name, "json") ||
	    fm_path_ext_eq(entry->name, "c") ||
	    fm_path_ext_eq(entry->name, "h") ||
	    fm_path_ext_eq(entry->name, "py") ||
	    fm_path_ext_eq(entry->name, "lua") ||
	    fm_path_ext_eq(entry->name, "sh")) {
		return (FM_ICON_TEXT);
	}
	return (FM_ICON_FILE);
}

const char *
fm_type_label(const fm_entry_t *entry)
{
	if (entry == NULL) {
		return ("");
	}
	if (entry->type == API_FS_TYPE_DIR) {
		return ("Folder");
	}
	if (entry->type == API_FS_TYPE_CHR) {
		return ("Device");
	}
	if (entry->type == API_FS_TYPE_PIPE) {
		return ("Pipe");
	}
	if (entry->type == API_FS_TYPE_LNK) {
		return ("Link");
	}
	switch (fm_icon_kind(entry)) {
	case FM_ICON_EXEC:
		return ("Program");
	case FM_ICON_IMAGE:
		return ("Image");
	case FM_ICON_AUDIO:
		return ("Audio");
	case FM_ICON_ARCHIVE:
		return ("Archive");
	case FM_ICON_TEXT:
		return ("Text");
	default:
		break;
	}
	return ("File");
}
