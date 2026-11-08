/* !DEFINES!

$define %type x4_key_name_t as native physical key and X keysym metadata
$define %func key_symbol as function with args uint32_t usage, uint32_t scalar
$define %func XGetKeyboardMapping as function with args Display *public,
	KeyCode first, int count, int *columns
$define %func XKeycodeToKeysym as function with args Display *display, KeyCode
	code, int level
$define %func XKeysymToKeycode as function with args Display *display, KeySym
	symbol
$define %func case_initialize as procedure with args void
$define %func XConvertCase as procedure with args KeySym symbol, KeySym
	*lower, KeySym *upper
$define %func XkbLookupKeySym as function with args Display *public, KeyCode
	code, unsigned int state, unsigned int *consumed, KeySym *symbol
$define %func XLookupString as function with args XKeyEvent *event, char
	*buffer, int capacity, KeySym *symbol, XComposeStatus *compose
$define %func XNewModifiermap as function with args int count
$define %func XGetModifierMapping as function with args Display *display
$define %func XFreeModifiermap as function with args XModifierKeymap *map
$define %func XRefreshKeyboardMapping as function with args XMappingEvent
	*event
$define %func XStringToKeysym as function with args const char *name
$define %func XKeysymToString as function with args KeySym symbol

*/

/* !SPACE!

$space %internal key_symbol, case_initialize
$space %export XGetKeyboardMapping, XKeycodeToKeysym, XKeysymToKeycode,
	XConvertCase, XkbLookupKeySym, XLookupString, XNewModifiermap,
	XGetModifierMapping, XFreeModifiermap, XRefreshKeyboardMapping,
	XStringToKeysym, XKeysymToString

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

#include "xlib_internal.h"

#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <ctype.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>

typedef struct {
	uint32_t usage;
	KeySym symbol;
	const char *name;
} x4_key_name_t;

static const x4_key_name_t special_keys[] = {
	{ 0x28, XK_Return, "Return" }, { 0x29, XK_Escape, "Escape" },
	{ 0x2a, XK_BackSpace, "BackSpace" }, { 0x2b, XK_Tab, "Tab" },
	{ 0x39, XK_Caps_Lock, "Caps_Lock" },
	{ 0x46, XK_Print, "Print" }, { 0x47, XK_Scroll_Lock, "Scroll_Lock" },
	{ 0x48, XK_Pause, "Pause" }, { 0x49, XK_Insert, "Insert" },
	{ 0x4a, XK_Home, "Home" }, { 0x4b, XK_Prior, "Prior" },
	{ 0x4c, XK_Delete, "Delete" }, { 0x4d, XK_End, "End" },
	{ 0x4e, XK_Next, "Next" }, { 0x4f, XK_Right, "Right" },
	{ 0x50, XK_Left, "Left" }, { 0x51, XK_Down, "Down" },
	{ 0x52, XK_Up, "Up" }, { 0x53, XK_Num_Lock, "Num_Lock" },
	{ 0x54, XK_KP_Divide, "KP_Divide" },
	{ 0x55, XK_KP_Multiply, "KP_Multiply" },
	{ 0x56, XK_KP_Subtract, "KP_Subtract" },
	{ 0x57, XK_KP_Add, "KP_Add" }, { 0x58, XK_KP_Enter, "KP_Enter" },
	{ 0x59, XK_KP_End, "KP_End" }, { 0x5a, XK_KP_Down, "KP_Down" },
	{ 0x5b, XK_KP_Next, "KP_Next" }, { 0x5c, XK_KP_Left, "KP_Left" },
	{ 0x5d, XK_KP_Begin, "KP_Begin" }, { 0x5e, XK_KP_Right, "KP_Right" },
	{ 0x5f, XK_KP_Home, "KP_Home" }, { 0x60, XK_KP_Up, "KP_Up" },
	{ 0x61, XK_KP_Prior, "KP_Prior" }, { 0x62, XK_KP_Insert, "KP_Insert" },
	{ 0x63, XK_KP_Delete, "KP_Delete" }, { 0x65, XK_Menu, "Menu" },
	{ 0x67, XK_KP_Equal, "KP_Equal" },
	{ 0xe0, XK_Control_L, "Control_L" }, { 0xe1, XK_Shift_L, "Shift_L" },
	{ 0xe2, XK_Alt_L, "Alt_L" }, { 0xe3, XK_Super_L, "Super_L" },
	{ 0xe4, XK_Control_R, "Control_R" }, { 0xe5, XK_Shift_R, "Shift_R" },
	{ 0xe6, XK_ISO_Level3_Shift, "ISO_Level3_Shift" },
	{ 0xe7, XK_Super_R, "Super_R" }
};
static pthread_once_t case_once = PTHREAD_ONCE_INIT;
static locale_t case_locale;

static KeySym
key_symbol(uint32_t usage, uint32_t scalar)
{
	size_t index;

	if (usage >= 0x3a && usage <= 0x45) {
		return (XK_F1 + usage - 0x3a);
	}
	if (usage >= 0x68 && usage <= 0x73) {
		return (XK_F13 + usage - 0x68);
	}
	if (usage >= 0x59 && usage <= 0x62 && scalar >= '0' && scalar <= '9') {
		return (XK_KP_0 + scalar - '0');
	}
	if (usage == 0x63 && scalar != 0) {
		return (XK_KP_Decimal);
	}
	for (index = 0; index < sizeof(special_keys) / sizeof(*special_keys);
	    index++) {
		if (special_keys[index].usage == usage) {
			return (special_keys[index].symbol);
		}
	}
	if (scalar == 0 || scalar > 0x10ffff ||
	    (scalar >= 0xd800 && scalar <= 0xdfff)) {
		return (NoSymbol);
	}
	return (scalar <= 255 ? scalar : 0x01000000u | scalar);
}

KeySym *
XGetKeyboardMapping(Display *public, KeyCode first, int count,
    int *columns)
{
	x4_packet_t reply;
	x4_keymap_info_t info;
	x4_display_t *display;
	KeySym *result, *cache;
	uint32_t range[2], scalar;
	uint64_t generation;
	size_t offset, batch, index, level, symbols, key;

	display = (x4_display_t *)public;
	*columns = 0;
	if (count < 0 || first < public->min_keycode ||
	    count > public->max_keycode - first + 1) {
		return (NULL);
	}
	result = calloc(count != 0 ? (size_t)count * 4 : 1, sizeof(*result));
	if (result == NULL) {
		return (NULL);
	}
	XLockDisplay(public);
	if (x4Rpc(display, X4_OP_KEYMAP_REFRESH, 0, NULL, 0, &reply) != 0 ||
	    reply.length != X4_PACKET_HEADER + sizeof(info)) {
		goto failed;
	}
	memcpy(&info, reply.data, sizeof(info));
	generation = info.generation;
	if (public->keysyms == NULL) {
		cache = calloc((size_t)(public->max_keycode - public->min_keycode + 1) *
		    4, sizeof(*cache));
		if (cache == NULL) {
			goto failed;
		}
		public->keysyms = cache;
		public->keysyms_per_keycode = 4;
	}
	if (display->keymap_generation != generation) {
		memset(&display->native_keys, 0, sizeof(display->native_keys));
		memset(public->keysyms, 0,
		    (size_t)(public->max_keycode - public->min_keycode + 1) *
		    4 * sizeof(*public->keysyms));
		display->keymap_generation = generation;
	}
	for (offset = 0; offset < (size_t)count; offset += batch) {
		batch = (size_t)count - offset;
		if (batch > 128) {
			batch = 128;
		}
		range[0] = first - 8u + (uint32_t)offset;
		range[1] = (uint32_t)batch;
		if (x4Rpc(display, X4_OP_KEYMAP_READ, 0, range, sizeof(range),
		    &reply) != 0) {
			goto failed;
		}
		symbols = batch * 4 * sizeof(uint32_t);
		if (reply.length != X4_PACKET_HEADER + sizeof(info) + symbols + batch) {
			goto failed;
		}
		memcpy(&info, reply.data, sizeof(info));
		if (info.generation != generation || info.first != range[0] ||
		    info.count != range[1]) {
			goto failed;
		}
		for (index = 0; index < batch; index++) {
			key = range[0] + index;
			display->native_keys.flags[key] =
			    reply.data[sizeof(info) + symbols + index];
			for (level = 0; level < 4; level++) {
				memcpy(&scalar, reply.data + sizeof(info) +
				    (index * 4 + level) * sizeof(scalar), sizeof(scalar));
				display->native_keys.symbols[key][level] = scalar;
				result[(offset + index) * 4 + level] =
				    key_symbol((uint32_t)key, scalar);
				public->keysyms[key * 4 + level] =
				    result[(offset + index) * 4 + level];
			}
		}
	}
	*columns = 4;
	XUnlockDisplay(public);
	return (result);

failed:
	XUnlockDisplay(public);
	free(result);
	return (NULL);
}

KeySym
XKeycodeToKeysym(Display *display, KeyCode code, int level)
{
	KeySym *mapping, result;
	int columns;

	if (level < 0 || level >= 4) {
		return (NoSymbol);
	}
	mapping = XGetKeyboardMapping(display, code, 1, &columns);
	result = mapping != NULL ? mapping[level] : NoSymbol;
	free(mapping);
	return (result);
}

KeyCode
XKeysymToKeycode(Display *display, KeySym symbol)
{
	KeySym *mapping;
	int columns, count, index, level;
	KeyCode result;

	count = display->max_keycode - display->min_keycode + 1;
	mapping = XGetKeyboardMapping(display, (KeyCode)display->min_keycode,
	    count, &columns);
	if (mapping == NULL) {
		return (0);
	}
	result = 0;
	for (index = 0; index < count && result == 0; index++) {
		for (level = 0; level < columns; level++) {
			if (mapping[index * columns + level] == symbol) {
				result = (KeyCode)(display->min_keycode + index);
				break;
			}
		}
	}
	free(mapping);
	return (result);
}

static void
case_initialize(void)
{
	case_locale = newlocale(LC_CTYPE_MASK, "C.UTF-8", NULL);
	if (case_locale == (locale_t)0) {
		case_locale = newlocale(LC_CTYPE_MASK, "C.utf8", NULL);
	}
}

void
XConvertCase(KeySym symbol, KeySym *lower, KeySym *upper)
{
	uint32_t scalar, low, high;

	*lower = *upper = symbol;
	scalar = (symbol & 0xff000000u) == 0x01000000u ?
	    (uint32_t)symbol & 0xffffffu : (uint32_t)symbol;
	if (symbol > 255 && (symbol & 0xff000000u) != 0x01000000u) {
		return;
	}
	(void)pthread_once(&case_once, case_initialize);
	low = case_locale != (locale_t)0 ? (uint32_t)towlower_l(scalar, case_locale) :
	    (uint32_t)towlower(scalar);
	high = case_locale != (locale_t)0 ? (uint32_t)towupper_l(scalar, case_locale) :
	    (uint32_t)towupper(scalar);
	*lower = low <= 255 ? low : 0x01000000u | low;
	*upper = high <= 255 ? high : 0x01000000u | high;
}

Bool
XkbLookupKeySym(Display *public, KeyCode code, unsigned int state,
    unsigned int *consumed, KeySym *symbol)
{
	x4_display_t *display;
	KeySym *mapping;
	uint32_t modifiers, scalar, usage;
	int columns;

	*symbol = NoSymbol;
	if (consumed != NULL) {
		*consumed = 0;
	}
	XLockDisplay(public);
	mapping = XGetKeyboardMapping(public, code, 1, &columns);
	if (mapping == NULL) {
		XUnlockDisplay(public);
		return (False);
	}
	free(mapping);
	display = (x4_display_t *)public;
	usage = code - 8u;
	modifiers = (state & ShiftMask ? KEYMAP_MOD_SHIFT : 0) |
	    (state & LockMask ? KEYMAP_MOD_CAPS : 0) |
	    (state & Mod2Mask ? KEYMAP_MOD_NUM : 0) |
	    (state & Mod5Mask ? KEYMAP_MOD_ALTGR : 0);
	scalar = keymapTranslate(&display->native_keys, usage, modifiers);
	*symbol = key_symbol(usage, scalar);
	if (consumed != NULL) {
		*consumed = ShiftMask | LockMask | Mod5Mask |
		    (display->native_keys.flags[usage] & KEYMAP_KEY_NUM ? Mod2Mask : 0);
	}
	XUnlockDisplay(public);
	return (*symbol != NoSymbol);
}

int
XLookupString(XKeyEvent *event, char *buffer, int capacity, KeySym *symbol,
    XComposeStatus *compose)
{
	KeySym key;
	uint32_t scalar;
	unsigned int consumed;

	if (compose != NULL) {
		compose->compose_ptr = NULL;
		compose->chars_matched = 0;
	}
	if (!XkbLookupKeySym(event->display, (KeyCode)event->keycode,
	    event->state, &consumed, &key)) {
		if (symbol != NULL) {
			*symbol = NoSymbol;
		}
		return (0);
	}
	if (symbol != NULL) {
		*symbol = key;
	}
	scalar = (uint32_t)key;
	if (key >= XK_KP_0 && key <= XK_KP_9) {
		scalar = '0' + (uint32_t)(key - XK_KP_0);
	} else {
		switch (key) {
		case XK_Return:
		case XK_KP_Enter: scalar = 13; break;
		case XK_Tab: scalar = 9; break;
		case XK_BackSpace: scalar = 8; break;
		case XK_Escape: scalar = 27; break;
		case XK_Delete: scalar = 127; break;
		case XK_KP_Space: scalar = ' '; break;
		case XK_KP_Decimal: scalar = '.'; break;
		case XK_KP_Add: scalar = '+'; break;
		case XK_KP_Subtract: scalar = '-'; break;
		case XK_KP_Multiply: scalar = '*'; break;
		case XK_KP_Divide: scalar = '/'; break;
		case XK_KP_Equal: scalar = '='; break;
		default: break;
		}
	}
	if (scalar > 255 || capacity <= 0 || buffer == NULL) {
		return (0);
	}
	if ((event->state & ControlMask) != 0) {
		if ((scalar >= '@' && scalar <= '_') ||
		    (scalar >= 'a' && scalar <= 'z')) {
			scalar &= 31;
		} else if (scalar == ' ' || scalar == '2') {
			scalar = 0;
		} else if (scalar >= '3' && scalar <= '7') {
			scalar -= '3' - 27;
		} else if (scalar == '?' || scalar == '8') {
			scalar = 127;
		}
	}
	buffer[0] = (char)scalar;
	return (1);
}

XModifierKeymap *
XNewModifiermap(int count)
{
	XModifierKeymap *map;

	if (count < 0 || count > INT32_MAX / 8) {
		return (NULL);
	}
	map = calloc(1, sizeof(*map));
	if (map == NULL) {
		return (NULL);
	}
	map->modifiermap = calloc(count != 0 ? (size_t)count * 8 : 1, 1);
	if (map->modifiermap == NULL) {
		free(map);
		return (NULL);
	}
	map->max_keypermod = count;
	return (map);
}

XModifierKeymap *
XGetModifierMapping(Display *display)
{
	static const uint8_t usage[8][2] = {
		{ 0xe1, 0xe5 }, { 0x39, 0 }, { 0xe0, 0xe4 }, { 0xe2, 0 },
		{ 0x53, 0 }, { 0, 0 }, { 0xe3, 0xe7 }, { 0xe6, 0 }
	};
	XModifierKeymap *map;
	size_t group, slot;

	(void)display;
	map = XNewModifiermap(2);
	if (map == NULL) {
		return (NULL);
	}
	for (group = 0; group < 8; group++) {
		for (slot = 0; slot < 2; slot++) {
			if (usage[group][slot] != 0) {
				map->modifiermap[group * 2 + slot] = usage[group][slot] + 8;
			}
		}
	}
	return (map);
}

int
XFreeModifiermap(XModifierKeymap *map)
{
	if (map != NULL) {
		free(map->modifiermap);
		free(map);
	}
	return (1);
}

int
XRefreshKeyboardMapping(XMappingEvent *event)
{
	KeySym *mapping;
	int count, columns;

	count = event->request == MappingKeyboard ? event->count :
	    event->display->max_keycode - event->display->min_keycode + 1;
	mapping = XGetKeyboardMapping(event->display,
	    (KeyCode)(event->request == MappingKeyboard ? event->first_keycode :
	    event->display->min_keycode), count, &columns);
	free(mapping);
	return (mapping != NULL);
}

KeySym
XStringToKeysym(const char *name)
{
	char *end;
	unsigned long value;
	size_t index;

	if (name == NULL || *name == 0) {
		return (NoSymbol);
	}
	if (name[1] == 0) {
		return ((unsigned char)name[0]);
	}
	for (index = 0; index < sizeof(special_keys) / sizeof(*special_keys);
	    index++) {
		if (strcmp(name, special_keys[index].name) == 0) {
			return (special_keys[index].symbol);
		}
	}
	if (strcmp(name, "space") == 0) {
		return (XK_space);
	}
	if (strcmp(name, "Page_Up") == 0) {
		return (XK_Prior);
	}
	if (strcmp(name, "Page_Down") == 0) {
		return (XK_Next);
	}
	if (name[0] == 'F' && isdigit((unsigned char)name[1])) {
		value = strtoul(name + 1, &end, 10);
		return (*end == 0 && value >= 1 && value <= 35 ?
		    XK_F1 + value - 1 : NoSymbol);
	}
	if (strncmp(name, "KP_", 3) == 0 && name[3] >= '0' && name[3] <= '9' &&
	    name[4] == 0) {
		return (XK_KP_0 + (unsigned)(name[3] - '0'));
	}
	if (name[0] == 'U' && isxdigit((unsigned char)name[1])) {
		value = strtoul(name + 1, &end, 16);
		if (*end == 0 && value <= 0x10ffff &&
		    !(value >= 0xd800 && value <= 0xdfff)) {
			return (value <= 255 ? value : 0x01000000u | value);
		}
	}
	return (NoSymbol);
}

char *
XKeysymToString(KeySym symbol)
{
	char buffer[20];
	size_t index;

	for (index = 0; index < sizeof(special_keys) / sizeof(*special_keys);
	    index++) {
		if (special_keys[index].symbol == symbol) {
			return ((char *)special_keys[index].name);
		}
	}
	if (symbol >= XK_F1 && symbol <= XK_F35) {
		(void)snprintf(buffer, sizeof(buffer), "F%lu", symbol - XK_F1 + 1);
		return (XrmQuarkToString(XrmStringToQuark(buffer)));
	}
	if (symbol >= XK_KP_0 && symbol <= XK_KP_9) {
		(void)snprintf(buffer, sizeof(buffer), "KP_%lu", symbol - XK_KP_0);
		return (XrmQuarkToString(XrmStringToQuark(buffer)));
	}
	if (symbol == XK_space) {
		return ("space");
	}
	if (symbol > 32 && symbol < 127) {
		buffer[0] = (char)symbol;
		buffer[1] = 0;
		return (XrmQuarkToString(XrmStringToQuark(buffer)));
	}
	if ((symbol & 0xff000000u) == 0x01000000u) {
		(void)snprintf(buffer, sizeof(buffer), "U%04lX", symbol & 0xffffffu);
		return (XrmQuarkToString(XrmStringToQuark(buffer)));
	}
	return (NULL);
}
