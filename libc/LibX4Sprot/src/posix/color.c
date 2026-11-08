/* !DEFINES!

$define %func hex_component as function with args const char *text, size_t
	length, unsigned short *out, int scale
$define %func color_name_equal as function with args const char *left, const
	char *right
$define %func named_color as function with args const char *name, XColor
	*color
$define %func XParseColor as function with args Display *display, Colormap
	colormap, const char *name, XColor *color
$define %func XAllocColor as function with args Display *display, Colormap
	colormap, XColor *color
$define %func XAllocNamedColor as function with args Display *display,
	Colormap colormap, const char *name, XColor *screen, XColor *exact
$define %func XLookupColor as function with args Display *display, Colormap
	colormap, const char *name, XColor *exact, XColor *screen
$define %func XQueryColor as function with args Display *display, Colormap
	colormap, XColor *color
$define %func XQueryColors as function with args Display *display, Colormap
	colormap, XColor *colors, int count
$define %func XFreeColors as function with args Display *display, Colormap
	colormap, unsigned long *pixels, int count, unsigned long planes
$define %func XAllocColorCells as function with args Display *display,
	Colormap colormap, Bool contiguous, unsigned long *planes, unsigned int
	plane_count, unsigned long *pixels, unsigned int pixel_count
$define %func XStoreColors as function with args Display *display, Colormap
	colormap, XColor *colors, int count

*/

/* !SPACE!

$space %internal hex_component, color_name_equal, named_color
$space %export XParseColor, XAllocColor, XAllocNamedColor, XLookupColor,
	XQueryColor, XQueryColors, XFreeColors, XAllocColorCells, XStoreColors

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

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static int
hex_component(const char *text, size_t length, unsigned short *out, int scale)
{
	unsigned long value, maximum;
	size_t index;
	int digit;

	if (length == 0 || length > 4) {
		return (0);
	}
	value = 0;
	for (index = 0; index < length; index++) {
		digit = text[index] >= '0' && text[index] <= '9' ? text[index] - '0' :
		    text[index] >= 'a' && text[index] <= 'f' ? text[index] - 'a' + 10 :
		    text[index] >= 'A' && text[index] <= 'F' ? text[index] - 'A' + 10 : -1;
		if (digit < 0) {
			return (0);
		}
		value = value * 16 + (unsigned)digit;
	}
	maximum = (1ul << (length * 4)) - 1;
	*out = (unsigned short)(scale ? value * 65535 / maximum :
	    value << (16 - length * 4));
	return (1);
}

static int
color_name_equal(const char *left, const char *right)
{
	while (*left != 0 || *right != 0) {
		while (isspace((unsigned char)*left)) {
			left++;
		}
		while (isspace((unsigned char)*right)) {
			right++;
		}
		if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) {
			return (0);
		}
		if (*left == 0) {
			break;
		}
		left++;
		right++;
	}
	return (1);
}

static int
named_color(const char *name, XColor *color)
{
	FILE *file;
	char *line;
	size_t capacity;
	ssize_t length;
	unsigned int red, green, blue;
	int offset, found;

	file = fopen("/usr/share/X11/rgb.txt", "r");
	if (file == NULL) {
		file = fopen("/etc/X11/rgb.txt", "r");
	}
	found = 0;
	if (file != NULL) {
		line = NULL;
		capacity = 0;
		while ((length = getline(&line, &capacity, file)) >= 0) {
			offset = 0;
			if (sscanf(line, "%u %u %u %n", &red, &green, &blue, &offset) == 3 &&
			    offset > 0 && red < 256 && green < 256 && blue < 256) {
				if (length > 0 && line[length - 1] == '\n') {
					line[length - 1] = 0;
				}
				if (color_name_equal(name, line + offset)) {
					color->red = (unsigned short)(red * 257);
					color->green = (unsigned short)(green * 257);
					color->blue = (unsigned short)(blue * 257);
					found = 1;
					break;
				}
			}
		}
		free(line);
		(void)fclose(file);
	}
	if (!found && (strcasecmp(name, "black") == 0 ||
	    strcasecmp(name, "white") == 0)) {
		color->red = color->green = color->blue =
		    strcasecmp(name, "white") == 0 ? 65535 : 0;
		found = 1;
	}
	return (found);
}

Status
XParseColor(Display *display, Colormap colormap, const char *name,
    XColor *color)
{
	const char *start, *end;
	unsigned short components[3];
	size_t length;
	double intensity;
	char *tail;
	int index, result;

	if (colormap != DefaultColormap(display, DefaultScreen(display))) {
		(void)x4XError((x4_display_t *)display, colormap, BadColor);
		return (0);
	}
	if (name == NULL || color == NULL) {
		return (0);
	}
	result = 1;
	if (*name == '#') {
		length = strlen(name + 1);
		if (length == 0 || length % 3 != 0 || length > 12) {
			return (0);
		}
		for (index = 0; index < 3; index++) {
			result &= hex_component(name + 1 + (size_t)index * length / 3,
			    length / 3, &components[index], 0);
		}
	} else if (strncasecmp(name, "rgb:", 4) == 0) {
		start = name + 4;
		for (index = 0; index < 3; index++) {
			end = index < 2 ? strchr(start, '/') : start + strlen(start);
			if (end == NULL || !hex_component(start, (size_t)(end - start),
			    &components[index], 1)) {
				return (0);
			}
			start = end + (index < 2 ? 1 : 0);
		}
	} else if (strncasecmp(name, "rgbi:", 5) == 0) {
		start = name + 5;
		for (index = 0; index < 3; index++) {
			intensity = strtod(start, &tail);
			if (tail == start || !(intensity >= 0 && intensity <= 1) ||
			    (index < 2 ? *tail != '/' : *tail != 0)) {
				return (0);
			}
			components[index] = (unsigned short)(intensity * 65535 + 0.5);
			start = tail + (index < 2 ? 1 : 0);
		}
	} else {
		result = named_color(name, color);
		if (result) {
			color->flags = DoRed | DoGreen | DoBlue;
		}
		return (result);
	}
	if (result) {
		color->red = components[0];
		color->green = components[1];
		color->blue = components[2];
		color->flags = DoRed | DoGreen | DoBlue;
	}
	return (result);
}

Status
XAllocColor(Display *display, Colormap colormap, XColor *color)
{
	if (colormap != DefaultColormap(display, DefaultScreen(display))) {
		(void)x4XError((x4_display_t *)display, colormap, BadColor);
		return (0);
	}
	color->pixel = ((unsigned long)(color->red >> 8) << 16) |
	    ((unsigned long)(color->green >> 8) << 8) | (color->blue >> 8);
	color->red = (unsigned short)((color->red >> 8) * 257);
	color->green = (unsigned short)((color->green >> 8) * 257);
	color->blue = (unsigned short)((color->blue >> 8) * 257);
	color->flags = DoRed | DoGreen | DoBlue;
	return (1);
}

Status
XAllocNamedColor(Display *display, Colormap colormap, const char *name,
    XColor *screen, XColor *exact)
{
	if (!XParseColor(display, colormap, name, exact)) {
		return (0);
	}
	*screen = *exact;
	return (XAllocColor(display, colormap, screen));
}

Status
XLookupColor(Display *display, Colormap colormap, const char *name,
    XColor *exact, XColor *screen)
{
	return (XAllocNamedColor(display, colormap, name, screen, exact));
}

int
XQueryColor(Display *display, Colormap colormap, XColor *color)
{
	if (colormap != DefaultColormap(display, DefaultScreen(display))) {
		(void)x4XError((x4_display_t *)display, colormap, BadColor);
		return (0);
	}
	color->red = (unsigned short)(((color->pixel >> 16) & 255) * 257);
	color->green = (unsigned short)(((color->pixel >> 8) & 255) * 257);
	color->blue = (unsigned short)((color->pixel & 255) * 257);
	color->flags = DoRed | DoGreen | DoBlue;
	return (1);
}

int
XQueryColors(Display *display, Colormap colormap, XColor *colors, int count)
{
	int index;

	for (index = 0; index < count; index++) {
		if (!XQueryColor(display, colormap, &colors[index])) {
			return (0);
		}
	}
	return (1);
}

int
XFreeColors(Display *display, Colormap colormap, unsigned long *pixels,
    int count, unsigned long planes)
{
	(void)pixels;
	(void)count;
	(void)planes;
	/* TrueColor pixels have no allocated writable cells to release. */
	if (colormap != DefaultColormap(display, DefaultScreen(display))) {
		(void)x4XError((x4_display_t *)display, colormap, BadColor);
		return (0);
	}
	return (1);
}

Status
XAllocColorCells(Display *display, Colormap colormap, Bool contiguous,
    unsigned long *planes, unsigned int plane_count, unsigned long *pixels,
    unsigned int pixel_count)
{
	(void)contiguous;
	(void)planes;
	(void)plane_count;
	(void)pixels;
	(void)pixel_count;
	(void)x4XError((x4_display_t *)display, colormap,
	    colormap == DefaultColormap(display, DefaultScreen(display)) ?
	    BadMatch : BadColor);
	return (0);
}

int
XStoreColors(Display *display, Colormap colormap, XColor *colors, int count)
{
	(void)colors;
	(void)count;
	(void)x4XError((x4_display_t *)display, colormap,
	    colormap == DefaultColormap(display, DefaultScreen(display)) ?
	    BadAccess : BadColor);
	return (0);
}
