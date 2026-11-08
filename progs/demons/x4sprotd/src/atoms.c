/* !DEFINES!

$define %type x4_atom_t as daemon-owned atom ID and immutable name
$define %func x4AtomsDispatch as function with args const x4_packet_t *,
	x4_packet_t *
$define %func x4AtomsClose as procedure with args void

*/

/* !SPACE!

$space %export x4AtomsDispatch, x4AtomsClose

*/

/*
 * BSD 2-Clause License
 *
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

#include "daemon.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

typedef struct x4_atom {
	struct x4_atom *next;
	char *name;
	uint32_t id;
} x4_atom_t;

static const char *const predefined[] = {
	NULL,
	"PRIMARY",
	"SECONDARY",
	"ARC",
	"ATOM",
	"BITMAP",
	"CARDINAL",
	"COLORMAP",
	"CURSOR",
	"CUT_BUFFER0",
	"CUT_BUFFER1",
	"CUT_BUFFER2",
	"CUT_BUFFER3",
	"CUT_BUFFER4",
	"CUT_BUFFER5",
	"CUT_BUFFER6",
	"CUT_BUFFER7",
	"DRAWABLE",
	"FONT",
	"INTEGER",
	"PIXMAP",
	"POINT",
	"RECTANGLE",
	"RESOURCE_MANAGER",
	"RGB_COLOR_MAP",
	"RGB_BEST_MAP",
	"RGB_BLUE_MAP",
	"RGB_DEFAULT_MAP",
	"RGB_GRAY_MAP",
	"RGB_GREEN_MAP",
	"RGB_RED_MAP",
	"STRING",
	"VISUALID",
	"WINDOW",
	"WM_COMMAND",
	"WM_HINTS",
	"WM_CLIENT_MACHINE",
	"WM_ICON_NAME",
	"WM_ICON_SIZE",
	"WM_NAME",
	"WM_NORMAL_HINTS",
	"WM_SIZE_HINTS",
	"WM_ZOOM_HINTS",
	"MIN_SPACE",
	"NORM_SPACE",
	"MAX_SPACE",
	"END_SPACE",
	"SUPERSCRIPT_X",
	"SUPERSCRIPT_Y",
	"SUBSCRIPT_X",
	"SUBSCRIPT_Y",
	"UNDERLINE_POSITION",
	"UNDERLINE_THICKNESS",
	"STRIKEOUT_ASCENT",
	"STRIKEOUT_DESCENT",
	"ITALIC_ANGLE",
	"X_HEIGHT",
	"QUAD_WIDTH",
	"WEIGHT",
	"POINT_SIZE",
	"RESOLUTION",
	"COPYRIGHT",
	"NOTICE",
	"FONT_NAME",
	"FAMILY_NAME",
	"FULL_NAME",
	"CAP_HEIGHT",
	"WM_CLASS",
	"WM_TRANSIENT_FOR",
};
static x4_atom_t *atoms;
static uint32_t next_atom = 69;

int
x4AtomsDispatch(const x4_packet_t *request, x4_packet_t *reply)
{
	x4_atom_t *atom;
	const char *name;
	char *copy;
	size_t length;
	uint32_t value, index;

	length = request->length - X4_PACKET_HEADER;
	if (request->opcode == X4_OP_ATOM_INTERN) {
		if (length < sizeof(value)) {
			reply->status = EINVAL;
			return (1);
		}
		memcpy(&value, request->data, sizeof(value));
		length -= sizeof(value);
		if (memchr(request->data + sizeof(value), 0, length) != NULL) {
			reply->status = EINVAL;
			return (1);
		}
		copy = malloc(length + 1);
		if (copy == NULL) {
			reply->status = ENOMEM;
			return (1);
		}
		memcpy(copy, request->data + sizeof(value), length);
		copy[length] = 0;
		index = 0;
		for (value = 1; value < sizeof(predefined) / sizeof(*predefined);
		    value++) {
			if (strcmp(copy, predefined[value]) == 0) {
				index = value;
				break;
			}
		}
		for (atom = atoms; atom != NULL && index == 0; atom = atom->next) {
			if (strcmp(copy, atom->name) == 0) {
				index = atom->id;
			}
		}
		memcpy(&value, request->data, sizeof(value));
		if (index == 0 && value == 0) {
			atom = calloc(1, sizeof(*atom));
			if (atom == NULL || next_atom == 0) {
				free(atom);
				free(copy);
				reply->status = ENOMEM;
				return (1);
			}
			atom->id = next_atom++;
			atom->name = copy;
			atom->next = atoms;
			atoms = atom;
			index = atom->id;
			copy = NULL;
		}
		free(copy);
		memcpy(reply->data, &index, sizeof(index));
		reply->length += sizeof(index);
		return (1);
	}
	if (request->opcode != X4_OP_ATOM_NAME) {
		return (0);
	}
	if (length != sizeof(value)) {
		reply->status = EINVAL;
		return (1);
	}
	memcpy(&value, request->data, sizeof(value));
	name = value > 0 && value < sizeof(predefined) / sizeof(*predefined) ?
	    predefined[value] : NULL;
	for (atom = atoms; atom != NULL && name == NULL; atom = atom->next) {
		if (atom->id == value) {
			name = atom->name;
		}
	}
	if (name == NULL) {
		reply->status = ENOENT;
		return (1);
	}
	length = strlen(name);
	memcpy(reply->data, name, length);
	reply->length += (uint32_t)length;
	return (1);
}

void
x4AtomsClose(void)
{
	x4_atom_t *atom;

	while (atoms != NULL) {
		atom = atoms;
		atoms = atom->next;
		free(atom->name);
		free(atom);
	}
	next_atom = 69;
}
