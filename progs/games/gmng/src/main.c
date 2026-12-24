/* !DEFINES!

$define %type entry as installed game and card content
$define %type card as a game's XML bindings, controls and process
$define %type manager as the LibG window and shared launcher state
$define %func select_game as procedure with args libg_elem_t *, void *
$define %func launch as procedure with args libg_elem_t *, void *
$define %func tick as procedure with args libg_window_t *, uint64_t, void *
$define %func input as function with args const sprot_event_t *, void *
$define %func add_card as function with args struct manager *, libg_elem_t *,
	int
$define %func setup as function with args struct manager *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal entry, games, card, manager, select_game, launch
$space %internal tick, input, add_card, setup
$space %export main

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

#include <errno.h>
#include <libg_window_sprot.h>
#include <libgame.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GMNG_DIR	"/usr/share/gmng/"
#define KEY_TAB		0x2b
#define ITEMS(a)	(sizeof(a) / sizeof((a)[0]))
#define GAME(id, title, description) \
	{ "/usr/games/bin/" id, title, description, GMNG_DIR "art/" id ".svg" }

struct entry {
	const char	*path, *title, *description, *art;
};

static const struct entry games[] = {
	GAME("pingpong", "Pingpong", "Play against the CPU or a friend"),
	GAME("tetris", "Tetris", "Rotate falling blocks and chain rows"),
	GAME("snake", "Snake", "Chase the gold fruit before it fades"),
	GAME("minesweeper", "Minesweeper", "Clear a field of hidden mines"),
	GAME("srace", "Simple Race", "Three cars on an endless 3D highway")
};

#define COUNT	((int)ITEMS(games))

struct card {
	libg_binding_t	bindings[6];
	struct manager	*manager;
	libg_elem_t	*title, *play;
	int		index, pid;
};

struct manager {
	struct card	cards[COUNT];
	char		note[128];
	libg_binding_t	bindings[3];
	libg_window_t	*window;
	uint64_t	next_check;
	int		running, selected, error;
	int		wide, show_art, show_details;
};

static void
select_game(libg_elem_t *elem, void *userdata)
{
	struct manager	*m;
	struct card	*card, *previous;

	(void)elem;
	card = userdata;
	m = card->manager;
	previous = &m->cards[m->selected];
	if (previous != card) {
		libgTextSetTone(previous->title, LIBG_TONE_DEFAULT);
		libgButtonSetStyle(previous->play, LIBG_BUTTON_STANDARD);
	}
	m->selected = card->index;
	libgTextSetTone(card->title, LIBG_TONE_ACCENT);
	libgButtonSetStyle(card->play, LIBG_BUTTON_ACCENT);
	if (!card->pid) {
		(void)libgElemFocus(card->play);
	}
}

static void
launch(libg_elem_t *elem, void *userdata)
{
	char			*args[2];
	const struct entry	*entry;
	struct manager		*m;
	struct card		*card;
	int			pid;

	card = userdata;
	select_game(elem, card);
	if (card->pid) {
		return;
	}
	m = card->manager;
	entry = &games[card->index];
	args[0] = (char *)entry->path;
	args[1] = NULL;
	pid = procSpawnNative(entry->path, args, environ);
	m->error = pid < 0;
	if (m->error) {
		snprintf(m->note, sizeof(m->note), "Cannot open %s  /  %s",
		    entry->title, strerror(errno));
	} else {
		card->pid = pid;
		m->running++;
		m->note[0] = '\0';
	}
}

static void
tick(libg_window_t *window, uint64_t now, void *userdata)
{
	struct manager	*m;
	libg_context_t	*ui;
	uint32_t	width, height;
	int		i, pid, status;

	m = userdata;
	ui = libgWindowContext(window);
	width = libgWidth(ui);
	height = libgHeight(ui);
	m->wide = width >= 470;
	m->show_art = width >= 396 && height >= 380;
	m->show_details = width >= 510 && height >= 400;
	if (!m->running || now < m->next_check) {
		return;
	}
	m->next_check = now + 100;
	while ((pid = procTryWait(&status)) > 0) {
		for (i = 0; i < COUNT; i++) {
			if (m->cards[i].pid != pid) {
				continue;
			}
			m->cards[i].pid = 0;
			m->running--;
			if (status != 0) {
				m->error = 1;
				snprintf(m->note, sizeof(m->note),
				    "%s exited with code %d",
				    games[i].title, status);
			}
			break;
		}
	}
}

static int
input(const sprot_event_t *event, void *userdata)
{
	struct manager	*m;
	uint32_t	key;
	int		reverse, index;

	m = userdata;
	if (event->kind != SPROT_EVENT_KEY ||
	    event->u.key.state != SPROT_KEY_STATE_PRESSED ||
	    event->object_id !=
	    sprot_surface_id(libgWindowSurface(m->window))) {
		return (0);
	}
	key = event->u.key.scancode;
	if (key == GAME_KEY_ESC) {
		libgWindowStop(m->window);
	} else if (key == GAME_KEY_UP || key == GAME_KEY_DOWN ||
	    key == KEY_TAB) {
		reverse = key == GAME_KEY_UP || (key == KEY_TAB &&
		    (event->u.key.modifiers & (SRAPI_MOD_LSHIFT |
		    SRAPI_MOD_RSHIFT)));
		index = (m->selected + (reverse ? COUNT - 1 : 1)) % COUNT;
		select_game(NULL, &m->cards[index]);
	} else if (key == GAME_KEY_ENTER || key == GAME_KEY_SPACE) {
		launch(NULL, &m->cards[m->selected]);
	} else if (key >= GAME_KEY_1 && key < GAME_KEY_1 + COUNT) {
		launch(NULL, &m->cards[key - GAME_KEY_1]);
	} else {
		return (0);
	}
	return (1);
}

#define FLAG(name, field) \
	(libg_binding_t){ name, &(field), sizeof(field), LIBG_BIND_BOOL }
#define LABEL(name, text) \
	(libg_binding_t){ name, (void *)(text), strlen(text) + 1, \
	    LIBG_BIND_STRING }

static int
add_card(struct manager *m, libg_elem_t *list, int index)
{
	static const libg_action_t actions[] = {
		{ "Select", select_game },
		{ "Play", launch }
	};
	const struct entry	*entry;
	struct card		*card;
	libg_elem_t		*root;
	int			rc;

	rc = libgLoadXmlFile(libgWindowContext(m->window), GMNG_DIR "card.xml",
	    &root);
	if (rc != LIBG_OK) {
		return (rc);
	}
	libgElemAddChild(list, root);
	card = &m->cards[index];
	card->manager = m;
	card->index = index;
	card->title = libgElemFind(root, "Title");
	card->play = libgElemFind(root, "Play");
	if (!card->title || !card->play) {
		return (LIBG_ERR_INVAL);
	}
	entry = &games[index];
	card->bindings[0] = LABEL("Title", entry->title);
	card->bindings[1] = LABEL("Description", entry->description);
	card->bindings[2] = LABEL("Artwork", entry->art);
	card->bindings[3] = FLAG("Running", card->pid);
	card->bindings[4] = FLAG("ShowArt", m->show_art);
	card->bindings[5] = FLAG("ShowDetails", m->show_details);
	return (libgXmlBind(root, card->bindings, ITEMS(card->bindings),
	    actions, ITEMS(actions), card));
}

static int
setup(struct manager *m)
{
	libg_theme_t	theme;
	libg_elem_t	*root, *list;
	int		i, rc;

	libgThemeDark(&theme);
	theme.layer = GAME_INK;
	theme.card = GAME_PANEL;
	theme.card_stroke = theme.stroke = GAME_EDGE;
	theme.text = GAME_TEXT;
	theme.text_secondary = GAME_MUTED;
	theme.control = 0xff304a67U;
	theme.control_hot = 0xff376685U;
	theme.control_pressed = 0xff537b94U;
	theme.accent = theme.success = GAME_MINT;
	theme.accent_text = GAME_INK;
	theme.focus = 0xff8cf8daU;
	theme.danger = GAME_RED;
	libgSetTheme(libgWindowContext(m->window), &theme);

	root = libgWindowRoot(m->window);
	list = libgElemFind(root, "Games");
	if (!list) {
		return (LIBG_ERR_INVAL);
	}
	m->bindings[0] = (libg_binding_t){ "Error", m->note, sizeof(m->note),
	    LIBG_BIND_STRING };
	m->bindings[1] = FLAG("HasError", m->error);
	m->bindings[2] = FLAG("Wide", m->wide);
	rc = libgXmlBind(root, m->bindings, ITEMS(m->bindings), NULL, 0, m);
	for (i = 0; rc == LIBG_OK && i < COUNT; i++) {
		rc = add_card(m, list, i);
	}
	if (rc == LIBG_OK) {
		select_game(NULL, &m->cards[0]);
		libgWindowSetHandlers(m->window, input, NULL, m);
	}
	return (rc);
}

int
main(int argc, char **argv, char **envp)
{
	struct manager	m;
	int		rc;

	(void)argc;
	(void)argv;
	(void)envp;
	(void)personality(API_PERSONALITY_NATIVE);
	memset(&m, 0, sizeof(m));
	rc = libgWindowOpen("Games", GMNG_DIR "gmng.xml", 640, 494, &m.window);
	if (rc == LIBG_OK) {
		rc = setup(&m);
	}
	if (rc == LIBG_OK) {
		rc = libgWindowRun(m.window, tick, &m);
	}
	if (rc != LIBG_OK) {
		fprintf(stderr, "gmng: window error %d\n", rc);
	}
	libgWindowClose(m.window);
	return (rc != LIBG_OK);
}
