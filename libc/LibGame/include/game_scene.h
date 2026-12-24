/* !DEFINES!

$define %type game_scene_t as offscreen SRAPI triangle batch
$define %type game_vertex as four signed 16.16 values and ARGB color
$define %func gameSceneCreate as function with args uint32_t, uint32_t,
	const struct srapi_shader_desc *, const struct srapi_shader_desc *
$define %func gameSceneDestroy as procedure with args game_scene_t *
$define %func gameSceneCompiled as function with args const game_scene_t *
$define %func gameSceneReserve as function with args game_scene_t *, uint32_t
$define %func gameSceneDraw as function with args game_scene_t *, game_t *,
	uint32_t, const int32_t *, uint32_t

*/

/* !SPACE!

$space %export game_scene_t, game_vertex, gameSceneCreate, gameSceneDestroy
$space %export gameSceneCompiled, gameSceneReserve, gameSceneDraw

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

#ifndef GAME_SCENE_H
#define GAME_SCENE_H

#include <libgame.h>
#include <srapi.h>

typedef struct game_scene game_scene_t;

struct game_vertex {
	int32_t		x, y, z, w;
	uint32_t	color;
};

GAME_API game_scene_t *gameSceneCreate(uint32_t width, uint32_t height,
	    const struct srapi_shader_desc *vs,
	    const struct srapi_shader_desc *fs);
GAME_API void	gameSceneDestroy(game_scene_t *scene);
GAME_API int	gameSceneCompiled(const game_scene_t *scene);

GAME_API struct game_vertex *gameSceneReserve(game_scene_t *scene,
	    uint32_t count);
GAME_API int	gameSceneDraw(game_scene_t *scene, game_t *g, uint32_t clear,
		    const int32_t *push, uint32_t count);

#endif
