/* !DEFINES!

$define %func libg_xml_kind as function with args const char *
$define %func libg_xml_number as function with args const char *, int32_t *
$define %func libg_xml_integer as function with args const xml_node_t *, const
	char *, int32_t *
$define %func libg_xml_sequence as function with args const char *, int32_t *,
	size_t, size_t *
$define %func libg_xml_thickness as function with args const char *,
	libg_thickness_t *
$define %func libg_xml_bool as function with args const char *, int *
$define %func libg_xml_expression as function with args libg_elem_t *, int,
	const char *
$define %func libg_xml_property as function with args libg_elem_t *, int, const
	char *
$define %func libg_xml_align as function with args const char *
$define %func libg_xml_apply as function with args libg_elem_t *, const
	xml_node_t *
$define %func libg_xml_build as function with args libg_context_t *, const
	xml_node_t *, libg_elem_t **
$define %func libgLoadXml as function with args libg_context_t *, const char *,
	libg_elem_t **
$define %func libgLoadXmlFile as function with args libg_context_t *, const char
	*, libg_elem_t **

*/

/* !SPACE!

$space %internal libg_xml_kind
$space %internal libg_xml_number
$space %internal libg_xml_integer
$space %internal libg_xml_sequence
$space %internal libg_xml_thickness
$space %internal libg_xml_bool
$space %internal libg_xml_expression
$space %internal libg_xml_property
$space %internal libg_xml_align
$space %internal libg_xml_apply
$space %internal libg_xml_build
$space %export libgLoadXml
$space %export libgLoadXmlFile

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
#include <xml.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libg_int.h"

static int
libg_xml_kind(const char *name)
{
	static const struct {
		const char *name;
		int kind;
	} kinds[] = {{"Window", LIBG_KIND_WINDOW},
		     {"StackPanel", LIBG_KIND_STACK},
		     {"Stack", LIBG_KIND_STACK},
		     {"Grid", LIBG_KIND_GRID},
		     {"DockPanel", LIBG_KIND_DOCK},
		     {"Canvas", LIBG_KIND_CANVAS},
		     {"ScrollViewer", LIBG_KIND_SCROLL},
		     {"Button", LIBG_KIND_BUTTON},
		     {"TextBlock", LIBG_KIND_TEXT},
		     {"TextBox", LIBG_KIND_TEXTBOX},
		     {"PasswordBox", LIBG_KIND_PASSWORD},
		     {"CheckBox", LIBG_KIND_CHECK},
		     {"ToggleSwitch", LIBG_KIND_TOGGLE},
		     {"RadioButton", LIBG_KIND_RADIO},
		     {"Slider", LIBG_KIND_SLIDER},
		     {"ProgressBar", LIBG_KIND_PROGRESS},
		     {"ListView", LIBG_KIND_LIST},
		     {"ComboBox", LIBG_KIND_COMBO},
		     {"Flyout", LIBG_KIND_FLYOUT},
		     {"ToolTip", LIBG_KIND_TOOLTIP},
		     {"ContentDialog", LIBG_KIND_DIALOG},
		     {"InfoBar", LIBG_KIND_INFOBAR},
		     {"CommandBar", LIBG_KIND_CMDBAR},
		     {"NavigationView", LIBG_KIND_NAV},
		     {"TitleBar", LIBG_KIND_TITLEBAR},
		     {"Image", LIBG_KIND_IMAGE},
		     {"Separator", LIBG_KIND_SEPARATOR},
		     {"Border", LIBG_KIND_BORDER},
		     {"TabView", LIBG_KIND_TABS},
		     {"TabItem", LIBG_KIND_TAB}};
	size_t i;

	for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
		if (strcmp(kinds[i].name, name) == 0) {
			return (kinds[i].kind);
		}
	}
	return (0);
}

static int
libg_xml_number(const char *text, int32_t *out)
{
	int64_t value;
	int negative;

	if (text == NULL || *text == '\0') {
		return (LIBG_ERR_PARSE);
	}
	if (strcmp(text, "Auto") == 0) {
		*out = LIBG_SIZE_AUTO;
		return (LIBG_OK);
	}
	if (strcmp(text, "*") == 0) {
		*out = LIBG_SIZE_STAR;
		return (LIBG_OK);
	}
	negative = *text == '-';
	if (negative) {
		text++;
	}
	if (*text < '0' || *text > '9') {
		return (LIBG_ERR_PARSE);
	}
	value = 0;
	while (*text >= '0' && *text <= '9') {
		value = value * 10 + *text++ - '0';
		if (value > (int64_t)INT32_MAX + negative) {
			return (LIBG_ERR_PARSE);
		}
	}
	if (*text != '\0') {
		return (LIBG_ERR_PARSE);
	}
	*out = (int32_t)(negative ? -value : value);
	return (LIBG_OK);
}

static int
libg_xml_integer(const xml_node_t *node, const char *name, int32_t *out)
{
	const char *text;

	text = xmlAttr(node, name);
	return (text != NULL ? libg_xml_number(text, out) : LIBG_OK);
}

static int
libg_xml_sequence(const char *text, int32_t *values, size_t max, size_t *count)
{
	char token[32];
	size_t len;

	*count = 0;
	while (*text != '\0') {
		while (*text == ' ' || *text == ',') {
			text++;
		}
		if (*text == '\0') {
			break;
		}
		len = 0;
		while (*text != '\0' && *text != ',' && *text != ' ') {
			if (len + 1 == sizeof(token)) {
				return (LIBG_ERR_PARSE);
			}
			token[len++] = *text++;
		}
		token[len] = '\0';
		if (*count == max ||
		    libg_xml_number(token, &values[*count]) != LIBG_OK) {
			return (LIBG_ERR_PARSE);
		}
		(*count)++;
	}
	return (*count != 0 ? LIBG_OK : LIBG_ERR_PARSE);
}

static int
libg_xml_thickness(const char *text, libg_thickness_t *out)
{
	int32_t values[4];
	size_t count;

	if (libg_xml_sequence(text, values, 4, &count) != LIBG_OK ||
	    count == 3) {
		return (LIBG_ERR_PARSE);
	}
	if (count == 1) {
		*out = (libg_thickness_t){values[0], values[0], values[0],
					  values[0]};
	} else if (count == 2) {
		*out = (libg_thickness_t){values[0], values[1], values[0],
					  values[1]};
	} else {
		*out = (libg_thickness_t){values[0], values[1], values[2],
					  values[3]};
	}
	return (LIBG_OK);
}

static int
libg_xml_bool(const char *text, int *value)
{
	if (strcasecmp(text, "true") == 0 || strcmp(text, "1") == 0) {
		*value = 1;
		return (LIBG_OK);
	}
	if (strcasecmp(text, "false") == 0 || strcmp(text, "0") == 0) {
		*value = 0;
		return (LIBG_OK);
	}
	return (LIBG_ERR_PARSE);
}

static int
libg_xml_expression(libg_elem_t *elem, int prop, const char *text)
{
	libg_expr_t *expr;
	size_t length;

	if (strncmp(text, "{Binding ", 9) != 0) {
		return (0);
	}
	expr = &elem->properties[prop];
	text += 9;
	if (*text == '!') {
		expr->negate = 1;
		text++;
	}
	length = strlen(text);
	if (length < 2 || text[length - 1] != '}' ||
	    length > sizeof(expr->name)) {
		return (-1);
	}
	memcpy(expr->name, text, length - 1);
	expr->name[length - 1] = '\0';
	return (1);
}

static int
libg_xml_property(libg_elem_t *elem, int prop, const char *text)
{
	int32_t value;
	int expression, result;

	expression = libg_xml_expression(elem, prop, text);
	if (expression != 0) {
		return (expression > 0 ? LIBG_OK : LIBG_ERR_PARSE);
	}
	if (prop == LIBG_PROP_TEXT) {
		return (libgElemTrySetText(elem, text));
	}
	if (prop == LIBG_PROP_SOURCE) {
		(void)libgElemSetSource(elem, text);
		return (LIBG_OK);
	}
	if (prop == LIBG_PROP_ITEMS) {
		return (LIBG_ERR_PARSE);
	}
	if (prop == LIBG_PROP_CHECKED || prop == LIBG_PROP_ENABLED ||
	    prop == LIBG_PROP_VISIBLE) {
		result = libg_xml_bool(text, &value);
	} else {
		result = libg_xml_number(text, &value);
	}
	if (result != LIBG_OK) {
		return (result);
	}
	switch (prop) {
	case LIBG_PROP_ENABLED:
		elem->enabled = value;
		break;
	case LIBG_PROP_VISIBLE:
		elem->visible = value;
		break;
	case LIBG_PROP_CHECKED:
		elem->checked = value;
		break;
	case LIBG_PROP_VALUE:
		elem->value = value;
		break;
	case LIBG_PROP_SELECTED:
		elem->selected = value;
		break;
	default:
		break;
	}
	return (LIBG_OK);
}

static int
libg_xml_align(const char *text)
{
	if (strcmp(text, "Start") == 0 || strcmp(text, "Left") == 0 ||
	    strcmp(text, "Top") == 0) {
		return (LIBG_ALIGN_START);
	}
	if (strcmp(text, "Center") == 0) {
		return (LIBG_ALIGN_CENTER);
	}
	if (strcmp(text, "End") == 0 || strcmp(text, "Right") == 0 ||
	    strcmp(text, "Bottom") == 0) {
		return (LIBG_ALIGN_END);
	}
	return (LIBG_ALIGN_STRETCH);
}

static int
libg_xml_apply(libg_elem_t *elem, const xml_node_t *node)
{
	static const struct {
		const char *name;
		int prop;
	} properties[] = {{"Text", LIBG_PROP_TEXT},
			  {"Content", LIBG_PROP_TEXT},
			  {"Header", LIBG_PROP_TEXT},
			  {"Title", LIBG_PROP_TEXT},
			  {"IsEnabled", LIBG_PROP_ENABLED},
			  {"IsVisible", LIBG_PROP_VISIBLE},
			  {"IsOn", LIBG_PROP_CHECKED},
			  {"IsChecked", LIBG_PROP_CHECKED},
			  {"Value", LIBG_PROP_VALUE},
			  {"SelectedIndex", LIBG_PROP_SELECTED},
			  {"ItemsSource", LIBG_PROP_ITEMS},
			  {"Source", LIBG_PROP_SOURCE}};
	static const char *events[] = {"Click", "Changed", "Submit"};
	const char *value;
	size_t i, count, length;
	int32_t max_length;
	int reorderable, result;

	value = xmlAttr(node, "Name");
	if (value != NULL) {
		if (strlen(value) >= sizeof(elem->name)) {
			return (LIBG_ERR_PARSE);
		}
		libgElemSetName(elem, value);
	}
	for (i = 0; i < sizeof(properties) / sizeof(properties[0]); i++) {
		value = xmlAttr(node, properties[i].name);
		if (value != NULL && libg_xml_property(elem, properties[i].prop,
						       value) != LIBG_OK) {
			return (LIBG_ERR_PARSE);
		}
	}
	if (node->first == NULL && node->text[0] != '\0' &&
	    elem->text[0] == '\0' &&
	    elem->properties[LIBG_PROP_TEXT].name[0] == '\0') {
		libgElemSetText(elem, node->text);
	}
	for (i = 0; i < LIBG_EVENT_COUNT; i++) {
		value = xmlAttr(node, events[i]);
		if (value != NULL) {
			length = strlen(value);
			if (length >= sizeof(elem->action_names[i])) {
				return (LIBG_ERR_PARSE);
			}
			memcpy(elem->action_names[i], value, length + 1);
		}
	}
	value = xmlAttr(node, "CanReorderItems");
	if (value != NULL) {
		if (libg_xml_bool(value, &reorderable) != LIBG_OK) {
			return (LIBG_ERR_PARSE);
		}
		result = libgListSetReorderable(elem, reorderable);
		if (result != LIBG_OK) {
			return (result);
		}
	}
	value = xmlAttr(node, "Reordered");
	if (value != NULL) {
		if (elem->list_drag == NULL) {
			return (LIBG_ERR_PARSE);
		}
		length = strlen(value);
		if (length >= sizeof(elem->list_drag->action)) {
			return (LIBG_ERR_PARSE);
		}
		memcpy(elem->list_drag->action, value, length + 1);
	}
	if (libg_xml_integer(node, "Width", &elem->req_w) != LIBG_OK ||
	    libg_xml_integer(node, "Height", &elem->req_h) != LIBG_OK ||
	    libg_xml_integer(node, "MinWidth", &elem->min_w) != LIBG_OK ||
	    libg_xml_integer(node, "MinHeight", &elem->min_h) != LIBG_OK ||
	    libg_xml_integer(node, "Spacing", &elem->spacing) != LIBG_OK ||
	    libg_xml_integer(node, "Minimum", &elem->vmin) != LIBG_OK ||
	    libg_xml_integer(node, "Maximum", &elem->vmax) != LIBG_OK ||
	    libg_xml_integer(node, "Columns", &elem->ncol) != LIBG_OK ||
	    libg_xml_integer(node, "Rows", &elem->nrow) != LIBG_OK ||
	    libg_xml_integer(node, "Grid.Column", &elem->col) != LIBG_OK ||
	    libg_xml_integer(node, "Grid.Row", &elem->row) != LIBG_OK ||
	    libg_xml_integer(node, "TabWidth", &elem->tab_width) != LIBG_OK) {
		return (LIBG_ERR_PARSE);
	}
	value = xmlAttr(node, "ColumnDefinitions");
	if (value != NULL) {
		if (libg_xml_sequence(value, elem->col_sizes, LIBG_GRID_MAX,
				      &count) != LIBG_OK) {
			return (LIBG_ERR_PARSE);
		}
		elem->ncol = (int)count;
	}
	value = xmlAttr(node, "RowDefinitions");
	if (value != NULL) {
		if (libg_xml_sequence(value, elem->row_sizes, LIBG_GRID_MAX,
				      &count) != LIBG_OK) {
			return (LIBG_ERR_PARSE);
		}
		elem->nrow = (int)count;
	}
	value = xmlAttr(node, "Margin");
	if (value != NULL &&
	    libg_xml_thickness(value, &elem->margin) != LIBG_OK) {
		return (LIBG_ERR_PARSE);
	}
	value = xmlAttr(node, "Padding");
	if (value != NULL &&
	    libg_xml_thickness(value, &elem->padding) != LIBG_OK) {
		return (LIBG_ERR_PARSE);
	}
	value = xmlAttr(node, "Orientation");
	if (value != NULL) {
		elem->orient = strcmp(value, "Horizontal") == 0
				   ? LIBG_ORIENT_HORIZONTAL
				   : LIBG_ORIENT_VERTICAL;
	}
	value = xmlAttr(node, "Align");
	if (value == NULL) {
		value = xmlAttr(node, "HorizontalAlignment");
	}
	if (value != NULL) {
		elem->halign = libg_xml_align(value);
	}
	value = xmlAttr(node, "Valign");
	if (value == NULL) {
		value = xmlAttr(node, "VerticalAlignment");
	}
	if (value != NULL) {
		elem->valign = libg_xml_align(value);
	}
	value = xmlAttr(node, "Style");
	if (value != NULL) {
		if (strcmp(value, "Accent") == 0) {
			elem->style = LIBG_BUTTON_ACCENT;
		} else if (strcmp(value, "Subtle") == 0) {
			elem->style = LIBG_BUTTON_SUBTLE;
		} else if (strcmp(value, "Title") == 0) {
			elem->style = LIBG_TYPE_TITLE;
		} else if (strcmp(value, "Subtitle") == 0) {
			elem->style = LIBG_TYPE_SUBTITLE;
		} else if (strcmp(value, "Caption") == 0) {
			elem->style = LIBG_TYPE_CAPTION;
		}
	}
	value = xmlAttr(node, "Tone");
	if (value != NULL) {
		if (strcmp(value, "Secondary") == 0) {
			elem->tone = LIBG_TONE_SECONDARY;
		} else if (strcmp(value, "Accent") == 0) {
			elem->tone = LIBG_TONE_ACCENT;
		} else if (strcmp(value, "Success") == 0) {
			elem->tone = LIBG_TONE_SUCCESS;
		} else if (strcmp(value, "Danger") == 0) {
			elem->tone = LIBG_TONE_DANGER;
		}
	}
	value = xmlAttr(node, "Dock");
	if (value != NULL) {
		if (strcmp(value, "Left") == 0) {
			elem->dock = LIBG_DOCK_LEFT;
		} else if (strcmp(value, "Top") == 0) {
			elem->dock = LIBG_DOCK_TOP;
		} else if (strcmp(value, "Right") == 0) {
			elem->dock = LIBG_DOCK_RIGHT;
		} else if (strcmp(value, "Bottom") == 0) {
			elem->dock = LIBG_DOCK_BOTTOM;
		} else {
			elem->dock = LIBG_DOCK_FILL;
		}
	}
	value = xmlAttr(node, "PlaceholderText");
	if (value != NULL) {
		length = strlen(value);
		if (length >= sizeof(elem->placeholder)) {
			return (LIBG_ERR_PARSE);
		}
		memcpy(elem->placeholder, value, length + 1);
	}
	value = xmlAttr(node, "IsReadOnly");
	if (value != NULL && libg_xml_bool(value, &elem->readonly) != LIBG_OK) {
		return (LIBG_ERR_PARSE);
	}
	max_length = (int32_t)elem->max_length;
	if (libg_xml_integer(node, "MaxLength", &max_length) != LIBG_OK ||
	    max_length < 0 || max_length >= LIBG_ELEM_TEXT_MAX) {
		return (LIBG_ERR_PARSE);
	}
	elem->max_length = (size_t)max_length;
	if (elem->tab_width <= 0 || elem->spacing < 0 ||
	    elem->ncol > LIBG_GRID_MAX || elem->nrow > LIBG_GRID_MAX) {
		return (LIBG_ERR_PARSE);
	}
	return (LIBG_OK);
}

static int
libg_xml_build(libg_context_t *ctx, const xml_node_t *node, libg_elem_t **out)
{
	libg_elem_t *elem, *child;
	const xml_node_t *item;
	libg_list_row_t *rows;
	size_t count, index;
	const char *text;
	int kind, result, selected;

	*out = NULL;
	kind = libg_xml_kind(node->name);
	if (kind == 0) {
		return (LIBG_ERR_PARSE);
	}
	elem = libgElemCreate(ctx, kind);
	if (elem == NULL) {
		return (LIBG_ERR_NOMEM);
	}
	result = libg_xml_apply(elem, node);
	if (result != LIBG_OK) {
		libgElemDestroy(elem);
		return (result);
	}
	if (kind == LIBG_KIND_LIST || kind == LIBG_KIND_COMBO) {
		count = 0;
		for (item = node->first; item != NULL; item = item->next) {
			if (strcmp(item->name, "ListViewItem") != 0 &&
			    strcmp(item->name, "ComboBoxItem") != 0) {
				libgElemDestroy(elem);
				return (LIBG_ERR_PARSE);
			}
			count++;
		}
		rows = count != 0 ? calloc(count, sizeof(*rows)) : NULL;
		if (count != 0 && rows == NULL) {
			libgElemDestroy(elem);
			return (LIBG_ERR_NOMEM);
		}
		index = 0;
		for (item = node->first; item != NULL; item = item->next) {
			text = xmlAttr(item, "Content");
			rows[index].text = text != NULL ? text : item->text;
			rows[index].detail = xmlAttr(item, "Detail");
			index++;
		}
		result = libgListSetRows(elem, rows, count);
		free(rows);
	} else {
		selected = elem->selected;
		for (item = node->first; item != NULL; item = item->next) {
			result = libg_xml_build(ctx, item, &child);
			if (result != LIBG_OK ||
			    (kind == LIBG_KIND_TABS &&
			     child->kind != LIBG_KIND_TAB)) {
				if (result == LIBG_OK) {
					libgElemDestroy(child);
				}
				libgElemDestroy(elem);
				return (result != LIBG_OK ? result
							  : LIBG_ERR_PARSE);
			}
			libgElemAddChild(elem, child);
		}
		if (kind == LIBG_KIND_TABS) {
			libgTabsSelect(elem, selected);
		}
	}
	if (result != LIBG_OK) {
		libgElemDestroy(elem);
		return (result);
	}
	*out = elem;
	return (LIBG_OK);
}

int
libgLoadXml(libg_context_t *ctx, const char *xml, libg_elem_t **out)
{
	xml_node_t *root;
	int result;

	if (ctx == NULL || xml == NULL || out == NULL) {
		return (LIBG_ERR_INVAL);
	}
	*out = NULL;
	if (xmlParse(xml, &root) != XML_OK) {
		return (LIBG_ERR_PARSE);
	}
	result = libg_xml_build(ctx, root, out);
	xmlFree(root);
	return (result);
}

int
libgLoadXmlFile(libg_context_t *ctx, const char *path, libg_elem_t **out)
{
	FILE *file;
	char *buffer;
	long size;
	int result;

	if (ctx == NULL || path == NULL || out == NULL) {
		return (LIBG_ERR_INVAL);
	}
	*out = NULL;
	file = fopen(path, "r");
	if (file == NULL) {
		return (LIBG_ERR_INVAL);
	}
	if (fseek(file, 0, SEEK_END) != 0) {
		fclose(file);
		return (LIBG_ERR_INVAL);
	}
	size = ftell(file);
	if (size <= 0 || size > 1024 * 1024 || fseek(file, 0, SEEK_SET) != 0) {
		fclose(file);
		return (LIBG_ERR_INVAL);
	}
	buffer = malloc((size_t)size + 1);
	if (buffer == NULL) {
		fclose(file);
		return (LIBG_ERR_NOMEM);
	}
	if (fread(buffer, 1, (size_t)size, file) != (size_t)size) {
		free(buffer);
		fclose(file);
		return (LIBG_ERR_INVAL);
	}
	buffer[size] = '\0';
	fclose(file);
	result = libgLoadXml(ctx, buffer, out);
	free(buffer);
	return (result);
}
