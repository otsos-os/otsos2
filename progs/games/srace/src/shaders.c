/* !DEFINES!

$define %type srapi_vm_inst as signed 16.16 shader operation
$define %func race_shaders as function with args void

*/

/* !SPACE!

$space %internal vertex, fragment, race_shaders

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

#include "view.h"

#define OP(op, dst, a, b)	SRAPI_VM_INST(SRAPI_VM_##op, dst, a, b, 0)
#define IMM(dst, value)		SRAPI_VM_INST(SRAPI_VM_MOV_IMM, dst, 0, 0, \
				    SRAPI_FIXED_FROM_INT(value))

static const struct srapi_vm_inst vertex[] = {
	OP(LOAD_IN, 0, SRAPI_IO_X, 0),
	OP(LOAD_IN, 1, SRAPI_IO_Y, 0),
	OP(LOAD_IN, 2, SRAPI_IO_Z, 0),
	OP(LOAD_IN, 3, SRAPI_IO_W, 0),
	OP(LOAD_PUSH, 4, LENS_X, 0),
	OP(LOAD_PUSH, 5, LENS_Y, 0),
	OP(LOAD_PUSH, 6, HORIZON, 0),
	OP(MUL, 0, 0, 4),
	OP(MUL, 1, 1, 5),
	OP(DIV, 0, 0, 2),
	OP(DIV, 1, 1, 2),
	OP(ADD, 1, 1, 6),
	OP(STORE_OUT, SRAPI_IO_X, 0, 0),
	OP(STORE_OUT, SRAPI_IO_Y, 1, 0),
	IMM(7, 8),
	OP(DIV, 7, 7, 2),
	OP(STORE_OUT, SRAPI_IO_Z, 7, 0),
	IMM(8, 18),
	IMM(9, 166),
	OP(SUB, 8, 2, 8),
	OP(DIV, 8, 8, 9),
	OP(CLAMP01, 8, 8, 0),
	IMM(9, 4),
	OP(MUL, 9, 9, 3),
	OP(CLAMP01, 9, 9, 0),
	OP(MUL, 8, 8, 9),
	OP(STORE_OUT, SRAPI_IO_U0, 8, 0),
	IMM(10, 0),
	OP(SUB, 10, 10, 3),
	OP(MAX, 10, 10, 3),
	OP(LOAD_IN, 11, SRAPI_IO_R, 0),
	OP(LOAD_IN, 12, SRAPI_IO_G, 0),
	OP(LOAD_IN, 13, SRAPI_IO_B, 0),
	OP(MUL, 11, 11, 10),
	OP(MUL, 12, 12, 10),
	OP(MUL, 13, 13, 10),
	OP(STORE_OUT, SRAPI_IO_R, 11, 0),
	OP(STORE_OUT, SRAPI_IO_G, 12, 0),
	OP(STORE_OUT, SRAPI_IO_B, 13, 0),
	OP(END, 0, 0, 0)
};

static const struct srapi_vm_inst fragment[] = {
	OP(LOAD_IN, 0, SRAPI_IO_X, 0),
	OP(LOAD_PUSH, 1, EXPOSURE, 0),
	OP(LOAD_PUSH, 2, VIGNETTE, 0),
	OP(MUL, 0, 0, 0),
	OP(MUL, 0, 0, 2),
	OP(SUB, 1, 1, 0),

	OP(LOAD_IN, 3, SRAPI_IO_U0, 0),
	OP(LOAD_IN, 4, SRAPI_IO_R, 0),
	OP(LOAD_IN, 5, SRAPI_IO_G, 0),
	OP(LOAD_IN, 6, SRAPI_IO_B, 0),
	OP(LOAD_PUSH, 7, FOG_R, 0),
	OP(LOAD_PUSH, 8, FOG_G, 0),
	OP(LOAD_PUSH, 9, FOG_B, 0),
	OP(SUB, 7, 7, 4),
	OP(SUB, 8, 8, 5),
	OP(SUB, 9, 9, 6),
	OP(MUL, 7, 7, 3),
	OP(MUL, 8, 8, 3),
	OP(MUL, 9, 9, 3),
	OP(ADD, 4, 4, 7),
	OP(ADD, 5, 5, 8),
	OP(ADD, 6, 6, 9),
	OP(MUL, 4, 4, 1),
	OP(MUL, 5, 5, 1),
	OP(MUL, 6, 6, 1),
	OP(STORE_OUT, SRAPI_IO_R, 4, 0),
	OP(STORE_OUT, SRAPI_IO_G, 5, 0),
	OP(STORE_OUT, SRAPI_IO_B, 6, 0),
	OP(END, 0, 0, 0)
};

game_scene_t *
race_shaders(void)
{
	struct srapi_shader_desc	vs, fs;

	vs.stage = SRAPI_SHADER_VERTEX;
	vs.code = vertex;
	vs.code_count = sizeof(vertex) / sizeof(vertex[0]);
	fs.stage = SRAPI_SHADER_FRAGMENT;
	fs.code = fragment;
	fs.code_count = sizeof(fragment) / sizeof(fragment[0]);
	return (gameSceneCreate(WIDTH / 2, HEIGHT / 2, &vs, &fs));
}
