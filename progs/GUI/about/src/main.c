/* !DEFINES!

$define %type struct about_app as fields window, bindings, name, version,
	machine, computer, processor, memory, uptime, graphics, next_update,
	memory_percent
$define %type about_app_t as bound system information snapshot
$define %func about_update as procedure with args about_app_t *
$define %func about_close as procedure with args libg_elem_t *, void *
$define %func about_tick as procedure with args libg_window_t *, uint64_t, void
	*
$define %func about_bind as procedure with args about_app_t *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal about_update
$space %internal about_close
$space %internal about_tick
$space %internal about_bind
$space %export main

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

#include <libg.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ABOUT_XML "/usr/share/about/about.xml"

typedef struct about_app {
	libg_window_t *window;
	libg_binding_t bindings[12];
	char name[128], version[128], machine[128], computer[128];
	char processor[128], memory[128], uptime[128], graphics[128];
	uint64_t next_update;
	int memory_percent;
} about_app_t;

static void
about_update(about_app_t *app)
{
	struct api_sysinfo system;
	struct api_timeinfo time;
	struct api_meminfo memory;
	struct api_drm_info display;
	struct api_cpuinfo *cpus;
	uint64_t used;
	uint32_t i, online;

	memset(&system, 0, sizeof(system));
	if (sysInfo(&system) == 0) {
		snprintf(app->name, sizeof(app->name), "%s %s", system.sysname,
			 system.release);
		snprintf(app->version, sizeof(app->version), "%s",
			 system.version);
		snprintf(app->machine, sizeof(app->machine), "%s",
			 system.machine);
		snprintf(app->computer, sizeof(app->computer), "%s",
			 system.nodename);
	}
	cpus = calloc(1, sizeof(*cpus));
	if (cpus != NULL) {
		if (sysCpuInfo(cpus) == 0) {
			online = 0;
			for (i = 0;
			     i < cpus->entry_count && i < API_CPUINFO_MAX_CPUS;
			     i++) {
				online += cpus->entries[i].online != 0;
			}
			snprintf(app->processor, sizeof(app->processor),
				 "%u processors, %u online", cpus->cpu_count,
				 online);
		}
		free(cpus);
	}
	memset(&memory, 0, sizeof(memory));
	if (sysMemInfo(&memory) == 0 && memory.ram_total_kb != 0) {
		used = memory.ram_free_kb < memory.ram_total_kb
			   ? memory.ram_total_kb - memory.ram_free_kb
			   : 0;
		app->memory_percent = (int)(used * 100 / memory.ram_total_kb);
		snprintf(app->memory, sizeof(app->memory),
			 "%llu MiB total, %llu MiB available",
			 (unsigned long long)(memory.ram_total_kb / 1024),
			 (unsigned long long)(memory.ram_free_kb / 1024));
	}
	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) == 0) {
		snprintf(app->uptime, sizeof(app->uptime),
			 "%llu days, %02llu:%02llu:%02llu",
			 (unsigned long long)(time.uptime_sec / 86400),
			 (unsigned long long)(time.uptime_sec / 3600 % 24),
			 (unsigned long long)(time.uptime_sec / 60 % 60),
			 (unsigned long long)(time.uptime_sec % 60));
	}
	memset(&display, 0, sizeof(display));
	if (drmInfo(&display) == 0 && display.available) {
		snprintf(app->graphics, sizeof(app->graphics), "%s, %u x %u",
			 display.driver_name, display.width, display.height);
	} else {
		snprintf(app->graphics, sizeof(app->graphics), "Unavailable");
	}
}

static void
about_close(libg_elem_t *elem, void *userdata)
{
	about_app_t *app;

	(void)elem;
	app = userdata;
	libgWindowStop(app->window);
}

static void
about_tick(libg_window_t *window, uint64_t now, void *userdata)
{
	about_app_t *app;

	(void)window;
	app = userdata;
	if (now >= app->next_update) {
		about_update(app);
		app->next_update = now + 1000;
	}
}

static void
about_bind(about_app_t *app)
{
	char *values[8];
	static const char *const names[] = {
	    "SystemName", "Version", "Architecture", "Computer",
	    "Processors", "Memory",  "Uptime",	     "Graphics"};
	size_t i;

	values[0] = app->name;
	values[1] = app->version;
	values[2] = app->machine;
	values[3] = app->computer;
	values[4] = app->processor;
	values[5] = app->memory;
	values[6] = app->uptime;
	values[7] = app->graphics;
	for (i = 0; i < 8; i++) {
		app->bindings[i].name = names[i];
		app->bindings[i].data = values[i];
		app->bindings[i].capacity = 128;
		app->bindings[i].kind = LIBG_BIND_STRING;
	}
	app->bindings[8].name = "MemoryUsage";
	app->bindings[8].data = &app->memory_percent;
	app->bindings[8].capacity = sizeof(app->memory_percent);
	app->bindings[8].kind = LIBG_BIND_INT;
}

int
main(int argc, char **argv, char **envp)
{
	static const libg_action_t actions[] = {{"Close", about_close}};
	about_app_t *app;
	int result;

	(void)argc;
	(void)argv;
	(void)envp;
	personality(API_PERSONALITY_NATIVE);
	app = calloc(1, sizeof(*app));
	if (app == NULL) {
		fprintf(stderr, "about: out of memory\n");
		return (1);
	}
	about_update(app);
	about_bind(app);
	result = libgWindowOpen("About", ABOUT_XML, 700, 610, &app->window);
	if (result == LIBG_OK) {
		result = libgXmlBind(libgWindowRoot(app->window), app->bindings,
				     9, actions,
				     sizeof(actions) / sizeof(actions[0]), app);
	}
	if (result == LIBG_OK) {
		result = libgWindowRun(app->window, about_tick, app);
	}
	if (result != LIBG_OK) {
		fprintf(stderr, "about: window error %d\n", result);
	}
	libgWindowClose(app->window);
	free(app);
	return (result == LIBG_OK ? 0 : 1);
}
