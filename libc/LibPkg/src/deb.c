/* !DEFINES!

$define %type deb_memory as growable control archive accumulator
$define %type deb_input as bounded archive member input
$define %type deb_output as output callback and retained error
$define %type deb_ar as archive callback and retained error
$define %type deb_walk as incremental tar parser and entry callback
$define %type deb_control as control file extraction state
$define %func deb_member_read as function with args input, buffer, size
$define %func deb_memory_write as function with args memory, data, size
$define %func deb_compression as function with args suffix, compression
$define %func deb_ar_entry as function with args archive, entry, read, context
$define %func deb_ar_dispatch as function with args state, entry, read, context
$define %func deb_output_write as function with args output, data, size
$define %func deb_decode_result as function with args result
$define %func deb_walk_entry as function with args
	state, entry, phase, data, size
$define %func deb_walk_write as function with args state, data, size
$define %func deb_tar_entry as function with args
	control, entry, phase, data, size
$define %func pkg_deb_open as function with args source, archive
$define %func pkg_deb_stream as function with args
	archive, member, write, argument
$define %func pkg_deb_control as function with args archive, database, text
$define %func pkg_deb_walk as function with args archive, member, callback, arg

*/

/* !SPACE!

$space %internal deb_member_read, deb_memory_write
$space %internal deb_compression, deb_ar_entry, deb_tar_entry
$space %internal deb_ar_dispatch, deb_output_write, deb_decode_result
$space %internal deb_walk_entry, deb_walk_write
$space %export pkg_deb_open, pkg_deb_stream, pkg_deb_control
$space %export pkg_deb_walk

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

#include <pkg_deb.h>
#include <stdlib.h>
#include <string.h>

struct deb_memory {
	char *data;
	size_t size, capacity;
};

struct deb_input {
	const struct pkg_source *source;
	uint64_t offset, remaining;
};

struct deb_control {
	struct deb_memory text;
	int found, active, error;
};

struct deb_output {
	la_write_fn write;
	void *argument;
	int error;
};

struct deb_ar {
	struct pkg_deb *archive;
	int error;
};

struct deb_walk {
	struct la_tar_parser *parser;
	la_tar_callback callback;
	void *argument;
	int error;
};

static long
deb_member_read(void *context, void *buffer, size_t size)
{
	struct deb_input *input;
	long got;

	input = context;
	if (size > input->remaining) {
		size = (size_t)input->remaining;
	}
	if (size == 0) {
		return (0);
	}
	got = input->source->read(input->source->context, input->offset,
	    buffer, size);
	if (got <= 0 || (size_t)got > size) {
		return (-1);
	}
	input->remaining -= (uint64_t)got;
	input->offset += (uint64_t)got;
	return ((long)got);
}

static int
deb_memory_write(void *context, const void *data, size_t size)
{
	struct deb_memory *memory;
	char *grown;
	size_t capacity, need;

	memory = context;
	if (memory->size == SIZE_MAX || size > SIZE_MAX - memory->size - 1) {
		return (PKG_EOVERFLOW);
	}
	need = memory->size + size + 1;
	if (need > memory->capacity) {
		capacity = memory->capacity == 0 ? 4096 : memory->capacity;
		while (capacity < need) {
			if (capacity > SIZE_MAX / 2) {
				capacity = need;
				break;
			}
			capacity *= 2;
		}
		grown = realloc(memory->data, capacity);
		if (grown == NULL) {
			return (PKG_ENOMEM);
		}
		memory->data = grown;
		memory->capacity = capacity;
	}
	memcpy(memory->data + memory->size, data, size);
	memory->size += size;
	memory->data[memory->size] = 0;
	return (PKG_OK);
}

static int
deb_compression(const char *suffix, enum pkg_compression *compression)
{
	if (*suffix == 0) {
		*compression = PKG_COMP_NONE;
	} else if (strcmp(suffix, ".gz") == 0) {
		*compression = PKG_COMP_GZIP;
	} else if (strcmp(suffix, ".xz") == 0) {
		*compression = PKG_COMP_XZ;
	} else if (strcmp(suffix, ".bz2") == 0) {
		*compression = PKG_COMP_BZIP2;
	} else if (strcmp(suffix, ".zst") == 0) {
		*compression = PKG_COMP_ZSTD;
	} else if (strcmp(suffix, ".lzma") == 0) {
		*compression = PKG_COMP_LZMA;
	} else {
		return (PKG_EFORMAT);
	}
	return (PKG_OK);
}

static int
deb_ar_entry(void *argument, const struct la_ar_entry *entry, la_read_fn read,
	     void *context)
{
	struct pkg_deb *archive;
	struct pkg_deb_member *member;
	size_t done;
	long got;
	char version[4];
	int ret;

	archive = argument;
	if (archive->members == 0) {
		if (strcmp(entry->name, "debian-binary") != 0 ||
		    entry->size != 4) {
			return (PKG_EFORMAT);
		}
		done = 0;
		while (done < 4) {
			got = read(context, version + done, 4 - done);
			if (got <= 0 || (size_t)got > 4 - done) {
				return (PKG_EIO);
			}
			done += (size_t)got;
		}
		if (memcmp(version, "2.0\n", 4) != 0) {
			return (PKG_EUNSUPPORTED);
		}
		archive->members = 1;
		return (PKG_OK);
	}
	if (entry->name[0] == '_') {
		return (PKG_OK);
	}
	if (strncmp(entry->name, "control.tar", 11) == 0 &&
	    archive->members == 1) {
		member = &archive->control;
		ret = deb_compression(entry->name + 11, &member->compression);
	} else if (strncmp(entry->name, "data.tar", 8) == 0 &&
		   archive->members == 2) {
		member = &archive->data;
		ret = deb_compression(entry->name + 8, &member->compression);
	} else {
		return (PKG_EFORMAT);
	}
	if (ret != PKG_OK || entry->size == 0) {
		return (PKG_EFORMAT);
	}
	member->offset = entry->offset;
	member->size = entry->size;
	archive->members++;
	return (PKG_OK);
}

/* Callbacks use PKG errors; archive readers have an independent namespace. */
static int
deb_ar_dispatch(void *argument, const struct la_ar_entry *entry,
		la_read_fn read, void *context)
{
	struct deb_ar *state;

	state = argument;
	state->error = deb_ar_entry(state->archive, entry, read, context);
	return (state->error);
}

static int
deb_decode_result(int result)
{
	switch (result) {
	case LA_INF_OK:
		return (PKG_OK);
	case LA_INF_IO:
		return (PKG_EIO);
	case LA_INF_NOMEM:
		return (PKG_ENOMEM);
	case LA_INF_OVERFLOW:
	case LA_INF_TOO_LARGE:
		return (PKG_EOVERFLOW);
	case LA_INF_UNSUPPORTED:
		return (PKG_EUNSUPPORTED);
	default:
		return (PKG_EFORMAT);
	}
}

int
pkg_deb_open(const struct pkg_source *source, struct pkg_deb *archive)
{
	struct deb_ar state;
	struct deb_input input;
	int ret;

	if (source == NULL || source->read == NULL || archive == NULL) {
		return (PKG_EINVAL);
	}
	memset(archive, 0, sizeof(*archive));
	archive->source = *source;
	input.source = &archive->source;
	input.offset = 0;
	input.remaining = source->size;
	state.archive = archive;
	state.error = 0;
	ret = la_ar_walk(deb_member_read, &input, deb_ar_dispatch,
			 &state);
	if (ret != 0 || archive->members != 3) {
		memset(archive, 0, sizeof(*archive));
		return (state.error != 0 ? state.error
			: ret != 0	 ? deb_decode_result(ret)
					 : PKG_EFORMAT);
	}
	return (PKG_OK);
}

static int
deb_output_write(void *context, const void *data, size_t size)
{
	struct deb_output *output;

	output = context;
	output->error = output->write(output->argument, data, size);
	return (output->error);
}

int
pkg_deb_stream(struct pkg_deb *archive, const struct pkg_deb_member *member,
	       la_write_fn write, void *argument)
{
	char buffer[32768];
	struct deb_output output;
	struct deb_input input;
	long got;
	int ret;

	if (archive == NULL || member == NULL || write == NULL ||
	    archive->source.read == NULL || archive->members != 3 ||
	    member->offset > archive->source.size ||
	    member->size > archive->source.size - member->offset) {
		return (PKG_EINVAL);
	}
	input.source = &archive->source;
	input.offset = member->offset;
	input.remaining = member->size;
	output.write = write;
	output.argument = argument;
	output.error = 0;
	if (member->compression == PKG_COMP_GZIP) {
		ret = la_gzip_stream(deb_member_read, &input, member->size,
				     deb_output_write, &output);
		return (output.error != 0 ? output.error
					  : deb_decode_result(ret));
	}
	if (member->compression == PKG_COMP_XZ) {
		ret = la_xz_stream(deb_member_read, &input, member->size,
				   deb_output_write, &output);
		return (output.error != 0 ? output.error
					  : deb_decode_result(ret));
	}
	if (member->compression != PKG_COMP_NONE) {
		return (PKG_EUNSUPPORTED);
	}
	while ((got = deb_member_read(&input, buffer, sizeof(buffer))) > 0) {
		ret = write(argument, buffer, (size_t)got);
		if (ret != 0) {
			return (ret);
		}
	}
	return (got < 0 ? PKG_EIO : PKG_OK);
}

static int
deb_walk_entry(void *argument, const struct la_tar_entry *entry, int phase,
	       const void *data, size_t size)
{
	struct deb_walk *state;

	state = argument;
	if (state->callback != NULL) {
		state->error =
		    state->callback(state->argument, entry, phase, data, size);
	}
	return (state->error);
}

static int
deb_walk_write(void *argument, const void *data, size_t size)
{
	struct deb_walk *state;
	int ret;

	state = argument;
	ret = la_tar_feed(state->parser, data, size);
	return (state->error != 0 ? state->error : deb_decode_result(ret));
}

int
pkg_deb_walk(struct pkg_deb *archive, const struct pkg_deb_member *member,
	     la_tar_callback callback, void *argument)
{
	struct deb_walk state;
	int ret;

	if (archive == NULL || member == NULL || archive->source.read == NULL) {
		return (PKG_EINVAL);
	}
	memset(&state, 0, sizeof(state));
	state.callback = callback;
	state.argument = argument;
	ret = la_tar_create(deb_walk_entry, &state, &state.parser);
	if (ret != LA_INF_OK) {
		return (deb_decode_result(ret));
	}
	ret = pkg_deb_stream(archive, member, deb_walk_write, &state);
	if (ret == PKG_OK) {
		ret = deb_decode_result(la_tar_finish(state.parser));
	}
	la_tar_free(state.parser);
	return (ret);
}

static int
deb_tar_entry(void *argument, const struct la_tar_entry *entry, int phase,
	      const void *data, size_t size)
{
	struct deb_control *control;
	const char *path;

	control = argument;
	path = entry->path;
	while (path[0] == '.' && path[1] == '/') {
		path += 2;
	}
	if (phase == LA_TAR_BEGIN) {
		control->active = 0;
		if (strcmp(path, "control") == 0) {
			if (control->found || entry->type != '0' ||
			    entry->size == 0) {
				control->error = PKG_EFORMAT;
				return (control->error);
			}
			control->found = 1;
			control->active = 1;
		}
	} else if (phase == LA_TAR_DATA && control->active) {
		control->error = deb_memory_write(&control->text, data, size);
		return (control->error);
	}
	return (PKG_OK);
}

int
pkg_deb_control(struct pkg_deb *archive, struct pkg_db *db, char **text)
{
	struct deb_control control;
	struct pkg_control cursor;
	struct pkg_slice paragraph;
	int ret;

	if (archive == NULL || db == NULL) {
		return (PKG_EINVAL);
	}
	if (text != NULL) {
		*text = NULL;
	}
	memset(&control, 0, sizeof(control));
	ret = pkg_deb_walk(archive, &archive->control, deb_tar_entry, &control);
	if (ret != 0 || !control.found) {
		free(control.text.data);
		return (ret != 0 ? ret : PKG_EFORMAT);
	}
	pkg_control_init(&cursor, control.text.data, control.text.size);
	ret = pkg_control_next(&cursor, &paragraph);
	if (ret != PKG_ITEM ||
	    pkg_control_next(&cursor, &paragraph) != PKG_DONE) {
		free(control.text.data);
		return (PKG_EFORMAT);
	}
	ret = pkg_db_import(db, control.text.data, control.text.size, "local");
	if (ret == PKG_OK && text != NULL) {
		*text = control.text.data;
	} else {
		free(control.text.data);
	}
	return (ret);
}
