/* !DEFINES!

$define %type deb_action as program operation selected by command arguments
$define %func deb_usage as function with args stream
$define %func deb_write as function with args stream, data, size
$define %func deb_field as function with args archive, count, names
$define %func deb_contents as function with args
	argument, entry, phase, data, size
$define %func deb_permissions as procedure with args type, mode, text
$define %func deb_select as function with args argument, action
$define %func main as start with args argc, argv

*/

/* !SPACE!

$space %internal deb_usage, deb_write, deb_field, deb_contents
$space %internal deb_permissions, deb_select
$space %export main

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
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

#include <pm_file.h>
#include <stdlib.h>
#include <string.h>

enum deb_action {
	DEB_FIELD,
	DEB_CONTENTS,
	DEB_CONTROL_TAR,
	DEB_DATA_TAR
};

static int
deb_usage(FILE *stream)
{
	const char *text;

	text = "Usage: dpkg-deb ACTION ARCHIVE [FIELD...]\n"
	    "  -f, --field          Print control fields\n"
	    "  -c, --contents       List archive contents\n"
	    "      --ctrl-tarfile   Write the control tar to stdout\n"
	    "      --fsys-tarfile   Write the filesystem tar to stdout\n"
	    "  -h, --help           Show this help\n";
	return (fwrite(text, 1, strlen(text), stream) == strlen(text) ?
	    PKG_OK : PKG_EIO);
}

static int
deb_write(void *argument, const void *data, size_t size)
{
	FILE *stream;

	stream = argument;
	return (fwrite(data, 1, size, stream) == size ? PKG_OK : PKG_EIO);
}

static int
deb_field(struct pkg_deb *archive, int count, char **names)
{
	struct pkg_field field;
	struct pkg_db db;
	struct pkg_slice paragraph;
	char *text;
	int i, ret;

	pkg_db_init(&db);
	text = NULL;
	ret = pkg_deb_control(archive, &db, &text);
	if (ret == PKG_OK && count == 0) {
		ret = deb_write(stdout, text, strlen(text));
	} else if (ret == PKG_OK) {
		paragraph.data = text;
		paragraph.size = strlen(text);
		for (i = 0; i < count; i++) {
			ret = pkg_field_get(paragraph, names[i], &field);
			if (ret < 0) {
				break;
			}
			if (ret == PKG_ITEM) {
				if (count > 1 &&
				    (deb_write(stdout, field.name.data,
				    field.name.size) != PKG_OK ||
				    deb_write(stdout, ": ", 2) != PKG_OK)) {
					ret = PKG_EIO;
					break;
				}
				ret = deb_write(stdout, field.value.data,
				    field.value.size);
				if (ret != PKG_OK) {
					break;
				}
			} else if (count > 1) {
				continue;
			}
			ret = deb_write(stdout, "\n", 1);
			if (ret != PKG_OK) {
				break;
			}
		}
	}
	free(text);
	pkg_db_free(&db);
	return (ret);
}

static void
deb_permissions(char type, uint32_t mode, char *text)
{
	static const char bits[] = "rwxrwxrwx";
	size_t i;

	text[0] = type == '5' ? 'd' : type == '2' ? 'l' :
	    type == '3' ? 'c' : type == '4' ? 'b' :
	    type == '6' ? 'p' : type == '1' ? 'h' : '-';
	for (i = 0; i < 9; i++) {
		text[i + 1] = mode & (1U << (8 - i)) ? bits[i] : '-';
	}
	if (mode & 04000) {
		text[3] = mode & 0100 ? 's' : 'S';
	}
	if (mode & 02000) {
		text[6] = mode & 0010 ? 's' : 'S';
	}
	if (mode & 01000) {
		text[9] = mode & 0001 ? 't' : 'T';
	}
	text[10] = 0;
}

static int
deb_contents(void *argument, const struct la_tar_entry *entry, int phase,
    const void *data, size_t size)
{
	char permissions[11];
	int ret;

	(void)argument;
	(void)data;
	(void)size;
	if (phase != LA_TAR_BEGIN) {
		return (PKG_OK);
	}
	deb_permissions(entry->type, entry->mode, permissions);
	ret = printf("%s %u/%u %llu %lld %s", permissions, entry->uid,
	    entry->gid, (unsigned long long)entry->size,
	    (long long)entry->mtime, entry->path);
	if (ret < 0) {
		return (PKG_EIO);
	}
	if (entry->type == '2') {
		ret = printf(" -> %s", entry->link);
	} else if (entry->type == '1') {
		ret = printf(" link to %s", entry->link);
	}
	return (ret < 0 || fputc('\n', stdout) == EOF ? PKG_EIO : PKG_OK);
}

static int
deb_select(const char *argument, enum deb_action *action)
{
	if (strcmp(argument, "-f") == 0 ||
	    strcmp(argument, "--field") == 0) {
		*action = DEB_FIELD;
	} else if (strcmp(argument, "-c") == 0 ||
	    strcmp(argument, "--contents") == 0) {
		*action = DEB_CONTENTS;
	} else if (strcmp(argument, "--ctrl-tarfile") == 0) {
		*action = DEB_CONTROL_TAR;
	} else if (strcmp(argument, "--fsys-tarfile") == 0) {
		*action = DEB_DATA_TAR;
	} else {
		return (PKG_EINVAL);
	}
	return (PKG_OK);
}

int
main(int argc, char **argv)
{
	struct pkg_deb archive;
	struct pm_file file;
	const struct pkg_deb_member *member;
	enum deb_action action;
	int ret, result;

	if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
	    strcmp(argv[1], "-h") == 0)) {
		ret = deb_usage(stdout);
		return (ret == PKG_OK && fflush(stdout) == 0 ? 0 : 1);
	}
	if (argc < 3 || deb_select(argv[1], &action) != PKG_OK ||
	    (action != DEB_FIELD && argc != 3)) {
		deb_usage(stderr);
		return (2);
	}
	ret = pm_file_open(argv[2], &file);
	if (ret == PKG_OK) {
		ret = pkg_deb_open(&file.source, &archive);
		if (ret == PKG_OK) {
			if (action == DEB_FIELD) {
				ret = deb_field(&archive, argc - 3, argv + 3);
			} else if (action == DEB_CONTENTS) {
				ret = pkg_deb_walk(&archive, &archive.data,
				    deb_contents, NULL);
			} else {
				member = action == DEB_CONTROL_TAR ?
				    &archive.control : &archive.data;
				ret = pkg_deb_stream(&archive, member,
				    deb_write, stdout);
			}
		}
		result = pm_file_close(&file);
		if (ret == PKG_OK) {
			ret = result;
		}
	}
	if (fflush(stdout) != 0 && ret == PKG_OK) {
		ret = PKG_EIO;
	}
	if (ret != PKG_OK) {
		fprintf(stderr, "dpkg-deb: %s: %s\n", argv[2],
		    pkg_strerror(ret));
	}
	return (ret == PKG_OK ? 0 : 1);
}
