/* !DEFINES!

$define %type game_scene as reusable SRAPI pipeline and mapped geometry
$define %func create_pipeline as function with args game_scene_t *
$define %func gameSceneCreate as function with args uint32_t, uint32_t,
	const struct srapi_shader_desc *, const struct srapi_shader_desc *
$define %func gameSceneDestroy as procedure with args game_scene_t *
$define %func gameSceneCompiled as function with args const game_scene_t *
$define %func grow_buffer as function with args game_scene_t *, uint32_t
$define %func gameSceneReserve as function with args game_scene_t *, uint32_t
$define %func gameSceneDraw as function with args game_scene_t *, game_t *,
	uint32_t, const int32_t *, uint32_t

*/

/* !SPACE!

$space %internal game_scene, create_pipeline, grow_buffer
$space %export gameSceneCreate, gameSceneDestroy, gameSceneCompiled
$space %export gameSceneReserve, gameSceneDraw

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

#include "game_internal.h"
#include <game_scene.h>
#include <stdlib.h>
#include <string.h>

struct game_scene {
	srapi_instance_t	*instance;
	srapi_device_t		*device;
	srapi_shader_t		*vs, *fs;
	srapi_pipeline_t	*pipeline;
	srapi_cmd_buffer_t	*cmd;
	srapi_buffer_t		*buffer;
	struct game_vertex	*vertices;
	uint32_t		count, capacity;
	int			failed, compiled;
};

static int
create_pipeline(game_scene_t *s)
{
	struct srapi_pipeline_desc	desc;
	struct srapi_vertex_layout	*layout;

	memset(&desc, 0, sizeof(desc));
	desc.vertex_shader = s->vs;
	desc.fragment_shader = s->fs;
	desc.flags = SRAPI_PIPELINE_DEPTH_GREATER;
	layout = &desc.vertex_layout;
	layout->stride = sizeof(struct game_vertex);
	layout->attr_count = 2;
	layout->attrs[0].location = SRAPI_VERTEX_LOCATION_POSITION;
	layout->attrs[0].format = SRAPI_VERTEX_FORMAT_FIXED4;
	layout->attrs[1].location = SRAPI_VERTEX_LOCATION_COLOR;
	layout->attrs[1].format = SRAPI_VERTEX_FORMAT_UNORM8_4;
	layout->attrs[1].offset = offsetof(struct game_vertex, color);
	return (srapiCreatePipeline(s->device, &desc, &s->pipeline));
}

game_scene_t *
gameSceneCreate(uint32_t width, uint32_t height,
    const struct srapi_shader_desc *vs, const struct srapi_shader_desc *fs)
{
	game_scene_t	*s;
	int		vertex, fragment;

	s = calloc(1, sizeof(*s));
	if (!s) {
		return (NULL);
	}
	if (srapiCreateInstance(NULL, &s->instance) ||
	    srapiCreateMemoryDevice(s->instance, width, height, &s->device) ||
	    srapiCreateShader(s->device, vs, &s->vs) ||
	    srapiCreateShader(s->device, fs, &s->fs) || create_pipeline(s) ||
	    srapiCreateCommandBuffer(s->device, &s->cmd)) {
		gameSceneDestroy(s);
		return (NULL);
	}
	vertex = srapiComputeShader(s->vs);
	fragment = srapiComputeShader(s->fs);
	s->compiled = vertex == SRAPI_OK && fragment == SRAPI_OK;
	return (s);
}

void
gameSceneDestroy(game_scene_t *s)
{
	if (!s) {
		return;
	}
	if (s->vertices) {
		srapiUnmapBuffer(s->buffer);
	}
	srapiDestroyCommandBuffer(s->cmd);
	srapiDestroyBuffer(s->buffer);
	srapiDestroyPipeline(s->pipeline);
	srapiDestroyShader(s->fs);
	srapiDestroyShader(s->vs);
	srapiDestroyDevice(s->device);
	srapiDestroyInstance(s->instance);
	free(s);
}

int
gameSceneCompiled(const game_scene_t *s)
{
	return (s->compiled);
}

static int
grow_buffer(game_scene_t *s, uint32_t need)
{
	struct srapi_buffer_desc	desc;
	srapi_buffer_t			*buffer;
	void				*data;
	uint32_t			capacity;

	capacity = s->capacity ? s->capacity : 1024;
	while (capacity < need) {
		if (capacity > UINT32_MAX / 2) {
			return (-1);
		}
		capacity *= 2;
	}
	desc.usage = SRAPI_BUFFER_VERTEX;
	desc.size = (size_t)capacity * sizeof(*s->vertices);
	if (srapiCreateBuffer(s->device, &desc, &buffer)) {
		return (-1);
	}
	if (srapiMapBuffer(buffer, &data)) {
		srapiDestroyBuffer(buffer);
		return (-1);
	}
	if (s->vertices) {
		memcpy(data, s->vertices, s->count * sizeof(*s->vertices));
		srapiUnmapBuffer(s->buffer);
	}
	srapiDestroyBuffer(s->buffer);
	s->buffer = buffer;
	s->vertices = data;
	s->capacity = capacity;
	return (0);
}

struct game_vertex *
gameSceneReserve(game_scene_t *s, uint32_t count)
{
	struct game_vertex	*first;
	void			*data;

	if (s->failed || !count || count % 3 || count > UINT32_MAX - s->count ||
	    (s->count + count > s->capacity &&
	    grow_buffer(s, s->count + count))) {
		s->failed = 1;
		return (NULL);
	}
	if (!s->vertices) {
		if (srapiMapBuffer(s->buffer, &data)) {
			s->failed = 1;
			return (NULL);
		}
		s->vertices = data;
	}
	first = s->vertices + s->count;
	s->count += count;
	return (first);
}

int
gameSceneDraw(game_scene_t *s, game_t *g, uint32_t clear,
    const int32_t *push, uint32_t count)
{
	srapi_cmd_buffer_t	*cmd;
	srapi_image_t		*image;
	uint32_t		n;

	cmd = s->cmd;
	n = s->count;
	s->count = 0;
	if (s->vertices) {
		srapiUnmapBuffer(s->buffer);
		s->vertices = NULL;
	}
	if (s->failed || !n) {
		s->failed = 0;
		return (-1);
	}
	if (srapiCmdBegin(cmd) || srapiCmdClearColor(cmd, clear) ||
	    srapiCmdBindPipeline(cmd, s->pipeline) ||
	    srapiCmdBindVertexBuffer(cmd, s->buffer) ||
	    (count && srapiCmdPushConstants(cmd, 0, push, count)) ||
	    srapiCmdDraw(cmd, 0, n) || srapiCmdEnd(cmd) || srapiSubmit(cmd)) {
		return (-1);
	}
	image = srapiDeviceBackbuffer(s->device);
	game_scale(g->pixels, g->width, g->width, g->height,
	    srapiImagePixels(image), srapiImageWidth(image),
	    srapiImageHeight(image));
	return (0);
}
