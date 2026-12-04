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

/* !DEFINES!

$define %type enum inst_page as the wizard's current page
$define %type struct inst_ui as window, job and XML binding data

$define %func inst_status as procedure with args struct inst_ui *, const char *
$define %func inst_show as procedure with args struct inst_ui *, enum inst_page
$define %func inst_disk_changed as procedure with args libg_elem_t *, void *
$define %func inst_rescan as procedure with args libg_elem_t *, void *
$define %func inst_options as procedure with args libg_elem_t *, void *
$define %func inst_review as procedure with args struct inst_ui *
$define %func inst_install as procedure with args libg_elem_t *, void *
$define %func inst_next as procedure with args libg_elem_t *, void *
$define %func inst_back as procedure with args libg_elem_t *, void *
$define %func inst_close as procedure with args libg_elem_t *, void *
$define %func inst_tick as procedure with args libg_window_t *, uint64_t, void *
$define %func inst_bind as function with args struct inst_ui *, libg_binding_t *
$define %func inst_ui_run as function with args inst_ctx_t *

*/

/* !SPACE!

$space %internal enum inst_page, struct inst_ui
$space %internal inst_status, inst_show, inst_disk_changed, inst_rescan
$space %internal inst_options, inst_review, inst_install, inst_next
$space %internal inst_back, inst_close
$space %internal inst_tick, inst_fields, inst_bind
$space %export inst_ui_run

*/

#include <libg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stage.h"
#include "ui.h"

#define INST_XML		"/usr/share/install/install.xml"
#define INST_MIB		(1024ULL * 1024ULL)
/* The FAT32 formatter needs room for its tables and 65525 data clusters. */
#define INST_ESP_MIN_MIB	33
#define INST_ESP_MAX_MIB	1024
#define INST_STATUS_COLUMNS	48

enum inst_page {
	INST_PAGE_DISK,
	INST_PAGE_OPTIONS,
	INST_PAGE_REVIEW,
	INST_PAGE_PROGRESS,
	INST_PAGE_DONE,
	INST_PAGE_FAILED,
	INST_PAGE_UNAVAILABLE,
};

struct inst_ui {
	libg_list_row_t		disk_rows[INST_CANDS_MAX];
	libg_list_row_t		tree_rows[INST_TREES_MAX];
	libg_list_model_t	disks, trees;
	char			disk_info[LDISK_PATH_MAX + INST_LABEL_MAX];
	char			status[INST_ERR_MAX];
	char			disk_label[INST_LABEL_MAX];
	char			root_size[INST_LABEL_MAX];
	char			layout[INST_LABEL_MAX];
	char			boot[INST_LABEL_MAX];
	char			payload[INST_LABEL_MAX];
	char			result[INST_LABEL_MAX];
	char			heading[48], next_text[32], close_text[16];
	char			stage[48], esp_size[5];
	inst_ctx_t		*ctx;
	libg_window_t		*window;
	struct inst_job		*job;
	uint64_t		root_bytes;
	enum inst_page		page;
	int			worker, result_code;
	int32_t			disk_index, percent;
	int32_t			have_bios, have_uefi, want_bios, want_uefi;
	int32_t			disk_page, options_page, review_page;
	int32_t			progress_page, result_page, show_status;
	int32_t			show_buttons, show_back, show_next, can_next;
	int32_t			can_install;
};

static void
inst_status(struct inst_ui *ui, const char *message)
{
	size_t	i, line, space;

	snprintf(ui->status, sizeof(ui->status), "%s", message);
	line = space = 0;
	for (i = 0; ui->status[i] != '\0'; i++) {
		if (ui->status[i] == '\n') {
			line = i + 1;
		} else if (ui->status[i] == ' ') {
			space = i;
		}
		if (i >= line + INST_STATUS_COLUMNS && space > line) {
			ui->status[space] = '\n';
			line = space + 1;
		}
	}
	ui->show_status = ui->status[0] != '\0';
}

static void
inst_show(struct inst_ui *ui, enum inst_page page)
{
	static const struct {
		const char	*heading, *next;
	} pages[] = {
		[INST_PAGE_DISK] = { "Choose a disk", "Continue" },
		[INST_PAGE_OPTIONS] = { "Installation options", "Review" },
		[INST_PAGE_REVIEW] = { "Review installation", "" },
		[INST_PAGE_PROGRESS] = { "Installing otsos", "" },
		[INST_PAGE_DONE] = { "Installation complete", "Reboot" },
		[INST_PAGE_FAILED] = { "Installation failed", "Start over" },
		[INST_PAGE_UNAVAILABLE] = { "Installer unavailable", "" },
	};

	ui->page = page;
	ui->disk_page = page == INST_PAGE_DISK;
	ui->options_page = page == INST_PAGE_OPTIONS;
	ui->review_page = page == INST_PAGE_REVIEW;
	ui->progress_page = page == INST_PAGE_PROGRESS;
	ui->result_page = page >= INST_PAGE_DONE;
	ui->show_buttons = !ui->progress_page;
	ui->show_back = ui->options_page || ui->review_page;
	ui->show_next = pages[page].next[0] != '\0';
	ui->can_next = ui->show_next;
	ui->can_install = 0;
	snprintf(ui->heading, sizeof(ui->heading), "%s", pages[page].heading);
	snprintf(ui->next_text, sizeof(ui->next_text), "%s", pages[page].next);
	snprintf(ui->close_text, sizeof(ui->close_text), "%s",
	    ui->result_page ? "Close" : "Cancel");
	inst_status(ui, "");
}

static void
inst_disk_changed(libg_elem_t *elem, void *userdata)
{
	struct inst_ui		*ui;
	inst_ctx_t		*ctx;
	const inst_cand_t	*cand;

	(void)elem;
	ui = userdata;
	ctx = ui->ctx;
	ctx->selected = -1;
	ui->can_next = 0;
	ui->disk_info[0] = '\0';
	if (ui->disk_index < 0 || ui->disk_index >= ctx->cand_count) {
		return;
	}
	cand = &ctx->cands[ui->disk_index];
	snprintf(ui->disk_info, sizeof(ui->disk_info),
	    "%s\n%llu sectors of %u bytes", cand->entry.path,
	    (unsigned long long)cand->entry.info.total_sectors,
	    cand->entry.info.sector_size);
	inst_status(ui, cand->usable ? "" : cand->reason);
	if (cand->usable) {
		ctx->selected = ui->disk_index;
		ui->can_next = 1;
		snprintf(ui->disk_label, sizeof(ui->disk_label), "%s",
		    cand->label);
	}
}

static void
inst_rescan(libg_elem_t *elem, void *userdata)
{
	struct inst_ui		*ui;
	inst_ctx_t		*ctx;
	const inst_cand_t	*cand;
	int			ret, i;

	(void)elem;
	ui = userdata;
	ctx = ui->ctx;
	inst_show(ui, INST_PAGE_DISK);
	inst_error_clear(ctx);
	ret = inst_scan(ctx);
	for (i = 0; i < ctx->cand_count; i++) {
		cand = &ctx->cands[i];
		ui->disk_rows[i].text = cand->label;
		ui->disk_rows[i].detail =
		    cand->usable ? cand->entry.info.model : cand->reason;
	}
	ui->disks.count = (size_t)ctx->cand_count;
	ui->disks.revision++;
	ui->disk_index = -1;
	inst_disk_changed(NULL, ui);
	if (ret != 0) {
		inst_status(ui, inst_error(ctx));
	}
}

static void
inst_options(libg_elem_t *elem, void *userdata)
{
	char			size[48];
	struct inst_ui		*ui;
	inst_ctx_t		*ctx;
	const ldisk_info_t	*disk;
	char			*end;
	uint64_t		used, root;
	unsigned long		mib;

	(void)elem;
	ui = userdata;
	ctx = ui->ctx;
	disk = &ctx->cands[ctx->selected].entry.info;
	mib = strtoul(ui->esp_size, &end, 10);
	ui->can_next = 0;
	ui->root_size[0] = '\0';
	if (end == ui->esp_size || *end != '\0' || mib < INST_ESP_MIN_MIB ||
	    mib > INST_ESP_MAX_MIB) {
		inst_status(ui, "Enter a whole number from 33 to 1024 MiB.");
		return;
	}
	ctx->esp_bytes = mib * INST_MIB;
	used = inst_sectors(INST_BIOS_BYTES, disk->sector_size) +
	    inst_sectors(ctx->esp_bytes, disk->sector_size);
	if (disk->total_sectors <= used) {
		inst_status(ui, "The disk is too small for this layout.");
		return;
	}
	root = disk->total_sectors - used;
	ui->root_bytes = inst_bytes(root, disk->sector_size);
	inst_size_label(size, sizeof(size), root, disk->sector_size);
	snprintf(ui->root_size, sizeof(ui->root_size),
	    "About %s for the system partition (NSFS)", size);

	ctx->want_bios = ui->have_bios && ui->want_bios;
	ctx->want_uefi = ui->have_uefi && ui->want_uefi;
	if (!ui->have_bios && !ui->have_uefi) {
		inst_status(ui, "This build has no boot components.");
	} else if (!ctx->want_bios && !ctx->want_uefi) {
		inst_status(ui, "Select at least one boot method.");
	} else {
		ui->can_next = 1;
		inst_status(ui, "");
	}
}

static void
inst_review(struct inst_ui *ui)
{
	char		size[48];
	inst_ctx_t	*ctx;
	const char	*boot;
	uint64_t	total;

	ctx = ui->ctx;
	inst_show(ui, INST_PAGE_REVIEW);
	snprintf(ui->layout, sizeof(ui->layout),
	    "%llu MiB for the EFI partition",
	    (unsigned long long)(ctx->esp_bytes / INST_MIB));
	boot = "Legacy BIOS";
	if (ctx->want_uefi) {
		boot = ctx->want_bios ? "UEFI and legacy BIOS" : "UEFI";
	}
	snprintf(ui->boot, sizeof(ui->boot), "Boot with %s", boot);
	ui->payload[0] = '\0';
	inst_error_clear(ctx);
	if (inst_copy_total(ctx, &total) != 0) {
		inst_status(ui, inst_error(ctx));
		return;
	}
	inst_size_label(size, sizeof(size), total, 1);
	snprintf(ui->payload, sizeof(ui->payload), "%s of system files to copy",
	    size);
	if (total >= ui->root_bytes) {
		inst_status(ui, "The system files will not fit on this disk.");
		return;
	}
	ui->can_install = 1;
}

static void
inst_install(libg_elem_t *elem, void *userdata)
{
	struct inst_ui	*ui;

	(void)elem;
	ui = userdata;
	if (ui->page != INST_PAGE_REVIEW || !ui->can_install) {
		return;
	}
	ui->worker = inst_run_start(ui->ctx, &ui->job);
	if (ui->worker < 0) {
		inst_status(ui, inst_error(ui->ctx));
		return;
	}
	ui->percent = 0;
	snprintf(ui->stage, sizeof(ui->stage), "%s",
	    inst_stage_name(INST_RUN_PREPARE));
	inst_show(ui, INST_PAGE_PROGRESS);
}

static void
inst_next(libg_elem_t *elem, void *userdata)
{
	struct inst_ui	*ui;

	(void)elem;
	ui = userdata;
	if (!ui->can_next) {
		return;
	}
	switch (ui->page) {
	case INST_PAGE_DISK:
		inst_show(ui, INST_PAGE_OPTIONS);
		inst_options(NULL, ui);
		break;
	case INST_PAGE_OPTIONS:
		inst_review(ui);
		break;
	case INST_PAGE_DONE:
		if (powerState(API_POWER_STATE_REBOOT) != 0) {
			inst_status(ui, "Could not reboot. Restart manually.");
		}
		break;
	case INST_PAGE_FAILED:
		inst_rescan(NULL, ui);
		break;
	default:
		break;
	}
}

static void
inst_back(libg_elem_t *elem, void *userdata)
{
	struct inst_ui	*ui;

	(void)elem;
	ui = userdata;
	if (ui->page == INST_PAGE_REVIEW) {
		inst_show(ui, INST_PAGE_OPTIONS);
		inst_options(NULL, ui);
	} else if (ui->page == INST_PAGE_OPTIONS) {
		inst_show(ui, INST_PAGE_DISK);
		inst_disk_changed(NULL, ui);
	}
}

static void
inst_close(libg_elem_t *elem, void *userdata)
{
	struct inst_ui	*ui;

	(void)elem;
	ui = userdata;
	libgWindowStop(ui->window);
}

static void
inst_tick(libg_window_t *window, uint64_t now, void *userdata)
{
	struct inst_ui	*ui;
	struct inst_job	*job;
	int		status, stage, finished;

	(void)window;
	(void)now;
	ui = userdata;
	job = ui->job;
	if (job == NULL) {
		return;
	}
	stage = __atomic_load_n(&job->stage, __ATOMIC_RELAXED);
	if (procTryWait(&status) <= 0) {
		ui->percent = __atomic_load_n(&job->percent, __ATOMIC_RELAXED);
		snprintf(ui->stage, sizeof(ui->stage), "%s",
		    inst_stage_name(stage));
		return;
	}

	finished = __atomic_load_n(&job->finished, __ATOMIC_ACQUIRE);
	ui->result_code = status != 0 || !finished;
	if (ui->result_code == 0) {
		inst_show(ui, INST_PAGE_DONE);
		snprintf(ui->result, sizeof(ui->result),
		    "otsos is ready to boot from %s.",
		    ui->ctx->cands[ui->ctx->selected].entry.info.name);
	} else {
		inst_show(ui, INST_PAGE_FAILED);
		stage = __atomic_load_n(&job->stage, __ATOMIC_RELAXED);
		snprintf(ui->result, sizeof(ui->result), "%s",
		    stage >= INST_RUN_PARTITION ?
		    "The disk may contain an incomplete installation." : "");
		inst_status(ui, finished && job->error[0] != '\0' ? job->error :
		    "The installation worker stopped unexpectedly.");
	}
	(void)memUnmap(job, sizeof(*job));
	ui->job = NULL;
	ui->worker = 0;
}

#define INST_BIND(name, field, kind) \
	{ name, offsetof(struct inst_ui, field), \
	    sizeof(((struct inst_ui *)0)->field), kind }

static const struct {
	const char	*name;
	size_t		offset, capacity;
	int		kind;
} inst_fields[] = {
	INST_BIND("Heading", heading, LIBG_BIND_STRING),
	INST_BIND("CloseText", close_text, LIBG_BIND_STRING),
	INST_BIND("NextText", next_text, LIBG_BIND_STRING),
	INST_BIND("ShowButtons", show_buttons, LIBG_BIND_BOOL),
	INST_BIND("ShowBack", show_back, LIBG_BIND_BOOL),
	INST_BIND("ShowNext", show_next, LIBG_BIND_BOOL),
	INST_BIND("CanNext", can_next, LIBG_BIND_BOOL),
	INST_BIND("DiskPage", disk_page, LIBG_BIND_BOOL),
	INST_BIND("Disks", disks, LIBG_BIND_LIST),
	INST_BIND("DiskIndex", disk_index, LIBG_BIND_INT),
	INST_BIND("DiskInfo", disk_info, LIBG_BIND_STRING),
	INST_BIND("OptionsPage", options_page, LIBG_BIND_BOOL),
	INST_BIND("EspSize", esp_size, LIBG_BIND_STRING),
	INST_BIND("RootSize", root_size, LIBG_BIND_STRING),
	INST_BIND("HaveBios", have_bios, LIBG_BIND_BOOL),
	INST_BIND("HaveUefi", have_uefi, LIBG_BIND_BOOL),
	INST_BIND("WantBios", want_bios, LIBG_BIND_BOOL),
	INST_BIND("WantUefi", want_uefi, LIBG_BIND_BOOL),
	INST_BIND("ReviewPage", review_page, LIBG_BIND_BOOL),
	INST_BIND("CanInstall", can_install, LIBG_BIND_BOOL),
	INST_BIND("DiskLabel", disk_label, LIBG_BIND_STRING),
	INST_BIND("LayoutSummary", layout, LIBG_BIND_STRING),
	INST_BIND("BootSummary", boot, LIBG_BIND_STRING),
	INST_BIND("Payload", payload, LIBG_BIND_STRING),
	INST_BIND("Trees", trees, LIBG_BIND_LIST),
	INST_BIND("ProgressPage", progress_page, LIBG_BIND_BOOL),
	INST_BIND("Stage", stage, LIBG_BIND_STRING),
	INST_BIND("Percent", percent, LIBG_BIND_INT),
	INST_BIND("ResultPage", result_page, LIBG_BIND_BOOL),
	INST_BIND("Result", result, LIBG_BIND_STRING),
	INST_BIND("Status", status, LIBG_BIND_STRING),
	INST_BIND("ShowStatus", show_status, LIBG_BIND_BOOL),
};

static int
inst_bind(struct inst_ui *ui, libg_binding_t *bindings)
{
	static const libg_action_t actions[] = {
		{ "Close", inst_close },
		{ "Back", inst_back },
		{ "Next", inst_next },
		{ "Install", inst_install },
		{ "Rescan", inst_rescan },
		{ "SelectDisk", inst_disk_changed },
		{ "Options", inst_options },
	};
	size_t	i;

	for (i = 0; i < sizeof(inst_fields) / sizeof(inst_fields[0]); i++) {
		bindings[i].name = inst_fields[i].name;
		bindings[i].data = (char *)ui + inst_fields[i].offset;
		bindings[i].capacity = inst_fields[i].capacity;
		bindings[i].kind = inst_fields[i].kind;
	}
	return (libgXmlBind(libgWindowRoot(ui->window), bindings,
	    sizeof(inst_fields) / sizeof(inst_fields[0]), actions,
	    sizeof(actions) / sizeof(actions[0]), ui));
}

int
inst_ui_run(inst_ctx_t *ctx)
{
	libg_binding_t	bindings[sizeof(inst_fields) / sizeof(inst_fields[0])];
	struct inst_ui	*ui;
	int		ret, i;

	ui = calloc(1, sizeof(*ui));
	if (ui == NULL) {
		fprintf(stderr, "install: out of memory\n");
		return (1);
	}
	ret = libgWindowOpen("Install otsos", INST_XML, 640, 484, &ui->window);
	if (ret != LIBG_OK) {
		fprintf(stderr, "install: cannot open the window (%d)\n", ret);
		free(ui);
		return (1);
	}

	ui->ctx = ctx;
	ui->disks.rows = ui->disk_rows;
	ui->trees.rows = ui->tree_rows;
	if (procPerm(0) != API_PROC_PERM_KUSR) {
		inst_fail(ctx, "System privileges are required to install.");
		ret = -1;
	} else {
		ret = inst_plan_load(ctx);
	}
	if (ret == 0) {
		ui->have_bios =
		    inst_module_by_role(&ctx->plan, INST_ROLE_STAGE1) != NULL &&
		    inst_module_by_role(&ctx->plan, INST_ROLE_STAGE2) != NULL;
		ui->have_uefi = inst_module_by_role(&ctx->plan, INST_ROLE_UEFI)
		    != NULL;
		ui->want_bios = ctx->want_bios;
		ui->want_uefi = ctx->want_uefi;
		for (i = 0; i < ctx->plan.tree_count; i++) {
			ui->tree_rows[i].text = ctx->plan.trees[i];
		}
		ui->trees.count = (size_t)ctx->plan.tree_count;
		snprintf(ui->esp_size, sizeof(ui->esp_size), "%llu",
		    (unsigned long long)(ctx->esp_bytes / INST_MIB));
		inst_rescan(NULL, ui);
	} else {
		inst_show(ui, INST_PAGE_UNAVAILABLE);
		inst_status(ui, inst_error(ctx));
		ui->result_code = 1;
	}

	ret = inst_bind(ui, bindings);
	if (ret == LIBG_OK) {
		ret = libgWindowRun(ui->window, inst_tick, ui);
	}
	libgWindowClose(ui->window);
	if (ui->job != NULL) {
		/* Wait for disk operations after the window closes. */
		if (procWait(&ui->result_code) != ui->worker) {
			ui->result_code = 1;
		}
		(void)memUnmap(ui->job, sizeof(*ui->job));
	}
	if (ret != LIBG_OK) {
		fprintf(stderr, "install: window error %d\n", ret);
		ui->result_code = 1;
	}
	ret = ui->result_code;
	free(ui);
	return (ret);
}
