/* !DEFINES!

$define %func settings_dns_valid as function with args const char *, uint32_t *
$define %func settings_dns_view as procedure with args settings_app_t *
$define %func settingsNetworkLoad as procedure with args settings_app_t *
$define %func settings_network_status as procedure with args settings_app_t *
$define %func settings_ping_start as procedure with args settings_app_t *
$define %func settingsNetworkTick as procedure with args settings_app_t *,
	uint64_t
$define %func settings_dhcp as procedure with args settings_app_t *, const char
	*, const char *
$define %func settingsDhcpConnect as procedure with args libg_elem_t *, void *
$define %func settingsDhcpRenew as procedure with args libg_elem_t *, void *
$define %func settingsDhcpRelease as procedure with args libg_elem_t *, void *
$define %func settingsDhcpStop as procedure with args libg_elem_t *, void *
$define %func settingsDhcpStatus as procedure with args libg_elem_t *, void *
$define %func settingsPing as procedure with args libg_elem_t *, void *
$define %func settingsDnsMode as procedure with args libg_elem_t *, void *
$define %func settingsDnsSelect as procedure with args libg_elem_t *, void *
$define %func settingsDnsNew as procedure with args libg_elem_t *, void *
$define %func settingsDnsAdd as procedure with args libg_elem_t *, void *
$define %func settingsDnsRemove as procedure with args libg_elem_t *, void *
$define %func settingsDnsSave as procedure with args libg_elem_t *, void *

*/

/* !SPACE!

$space %internal settings_dns_valid
$space %internal settings_dns_view
$space %export settingsNetworkLoad
$space %internal settings_network_status
$space %internal settings_ping_start
$space %export settingsNetworkTick
$space %internal settings_dhcp
$space %export settingsDhcpConnect
$space %export settingsDhcpRenew
$space %export settingsDhcpRelease
$space %export settingsDhcpStop
$space %export settingsDhcpStatus
$space %export settingsPing
$space %export settingsDnsMode
$space %export settingsDnsSelect
$space %export settingsDnsNew
$space %export settingsDnsAdd
$space %export settingsDnsRemove
$space %export settingsDnsSave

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

#include "settings.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
settings_dns_valid(const char *text, uint32_t *address)
{
	if (netIpv4Parse(text, address) != 0 || *address == 0 ||
	    *address == UINT32_MAX || (*address >> 24) == 0 ||
	    (*address >> 28) >= 14) {
		errno = EINVAL;
		return (-1);
	}
	return (0);
}

static void
settings_dns_view(settings_app_t *app)
{
	char **automatic;
	const char *source;
	size_t i, count, automatic_count, used;
	uint32_t address;
	int reg, changed, valid;

	automatic = NULL;
	automatic_count = 0;
	valid = 1;
	count = app->dns_count;
	if (app->dns_automatic) {
		count = 0;
		reg = regOpen("NETWORK", "DNS", API_REG_OPEN_READ, 0);
		if (reg >= 0) {
			valid = regGetStrings(reg, "Servers", &automatic,
					      &automatic_count) == 0;
			count = automatic_count;
			(void)regClose(reg);
		} else {
			valid = 0;
		}
	}
	if (count > SETTINGS_DNS_MAX) {
		valid = 0;
	}
	for (i = 0; valid && i < count; i++) {
		source = app->dns_automatic ? automatic[i] : app->dns_manual[i];
		if (settings_dns_valid(source, &address) != 0 ||
		    strlen(source) >= sizeof(app->dns_display[0])) {
			valid = 0;
		}
	}
	if (!valid) {
		count = 0;
	}
	changed = count != app->dns_model.count;
	for (i = 0; i < count; i++) {
		source = app->dns_automatic ? automatic[i] : app->dns_manual[i];
		if (strcmp(app->dns_display[i], source) != 0) {
			snprintf(app->dns_display[i],
				 sizeof(app->dns_display[i]), "%s", source);
			changed = 1;
		}
		app->dns_rows[i].text = app->dns_display[i];
		app->dns_rows[i].detail = app->dns_automatic
					      ? "Provided by the network"
					      : "Manual resolver";
	}
	app->dns_model.rows = app->dns_rows;
	if (changed) {
		app->dns_model.count = count;
		app->dns_model.revision++;
	}
	if (automatic != NULL) {
		regFreeStrings(automatic, automatic_count);
	}
	used = 0;
	app->dns_effective[0] = '\0';
	for (i = 0; i < count && used < sizeof(app->dns_effective) - 1; i++) {
		used +=
		    (size_t)snprintf(app->dns_effective + used,
				     sizeof(app->dns_effective) - used, "%s%s",
				     i == 0 ? "" : ", ", app->dns_display[i]);
	}
	if (!valid) {
		snprintf(app->dns_effective, sizeof(app->dns_effective),
			 "Network DNS settings are unavailable or invalid");
	} else if (count == 0) {
		snprintf(app->dns_effective, sizeof(app->dns_effective),
			 "No DNS servers configured");
	}
	app->dns_can_remove = !app->dns_automatic && app->dns_selected >= 0 &&
			      (size_t)app->dns_selected < app->dns_count;
}

void
settingsNetworkLoad(settings_app_t *app)
{
	char **servers;
	size_t count, i;
	uint32_t address;
	int reg;

	app->dns_automatic = 1;
	app->dns_valid = 0;
	reg = regOpen("network", "DNS", API_REG_OPEN_READ, 1);
	if (reg >= 0) {
		(void)regGetBool(reg, "Automatic", &app->dns_automatic);
		if (regGetStrings(reg, "Servers", &servers, &count) == 0) {
			app->dns_valid = count <= SETTINGS_DNS_MAX;
			for (i = 0; app->dns_valid && i < count; i++) {
				if (strlen(servers[i]) >=
					sizeof(app->dns_manual[0]) ||
				    settings_dns_valid(servers[i], &address) !=
					0) {
					app->dns_valid = 0;
					break;
				}
				snprintf(app->dns_manual[i],
					 sizeof(app->dns_manual[i]), "%s",
					 servers[i]);
			}
			app->dns_count = app->dns_valid ? count : 0;
			regFreeStrings(servers, count);
		}
		(void)regClose(reg);
	}
	if (!app->dns_valid) {
		settingsNote(app, "Cannot load manual DNS. Add servers to "
				  "replace the stored list.");
	}
	snprintf(app->network_status, sizeof(app->network_status),
		 "Not connected");
	snprintf(app->ping_status, sizeof(app->ping_status), "Not measured");
	settings_dns_view(app);
}

static void
settings_network_status(settings_app_t *app)
{
	char address[16], gateway[16], mask[16];
	int result;

	if (app->network_handle < 0) {
		app->network_handle =
		    netOpen(API_NET_PROTO_UDP, API_NET_MODE_DGRAM,
			    API_NET_OPEN_NONBLOCK);
	}
	memset(&app->iface, 0, sizeof(app->iface));
	result = app->network_handle < 0
		     ? -1
		     : netCtl(app->network_handle, API_NET_CTL_GET_IFACE,
			      &app->iface);
	if (result != 0 || (app->iface.flags & API_NET_IF_LOOPBACK) != 0) {
		snprintf(app->network_status, sizeof(app->network_status),
			 "Not connected");
		snprintf(app->network_details, sizeof(app->network_details),
			 "No network interface is available.");
		return;
	}
	snprintf(app->network_status, sizeof(app->network_status), "%s",
		 (app->iface.flags & (API_NET_IF_UP | API_NET_IF_RUNNING)) ==
			     (API_NET_IF_UP | API_NET_IF_RUNNING) &&
			 app->iface.ip != 0
		     ? "Connected"
		     : "Not connected");
	netIpv4Format(app->iface.ip, address, sizeof(address));
	netIpv4Format(app->iface.gateway, gateway, sizeof(gateway));
	netIpv4Format(app->iface.netmask, mask, sizeof(mask));
	snprintf(app->network_details, sizeof(app->network_details),
		 "%s  /  %s\nIPv4: %s    Netmask: %s\nGateway: %s    MTU: %u",
		 app->iface.name, app->iface.device, address, mask, gateway,
		 app->iface.mtu);
	if (app->ping_target[0] == '\0' && app->iface.gateway != 0) {
		snprintf(app->ping_target, sizeof(app->ping_target), "%s",
			 gateway);
	}
}

static void
settings_ping_start(settings_app_t *app)
{
	uint32_t address;

	if (settings_dns_valid(app->ping_target, &address) != 0) {
		snprintf(app->ping_status, sizeof(app->ping_status),
			 "Enter an IPv4 address.");
		return;
	}
	if (netPingBegin(&app->ping, address, app->iface.ifindex, 1500) != 0) {
		snprintf(app->ping_status, sizeof(app->ping_status),
			 "Ping failed: %s", strerror(errno));
		return;
	}
	app->ping_idle = 0;
	snprintf(app->ping_status, sizeof(app->ping_status), "Measuring...");
}

void
settingsNetworkTick(settings_app_t *app, uint64_t now)
{
	int result;

	if (now >= app->next_status) {
		settings_network_status(app);
		settings_dns_view(app);
	}
	if (app->ping.handle >= 0) {
		result = netPingStep(&app->ping);
		if (result != 0) {
			app->ping_idle = 1;
			if (result > 0) {
				snprintf(
				    app->ping_status, sizeof(app->ping_status),
				    "%llu.%03llu ms",
				    (unsigned long long)(app->ping.elapsed_us /
							 1000),
				    (unsigned long long)(app->ping.elapsed_us %
							 1000));
			} else {
				snprintf(app->ping_status,
					 sizeof(app->ping_status), "%s",
					 errno == ETIMEDOUT ? "No reply"
							    : strerror(errno));
			}
		}
	}
	if (now >= app->next_ping && app->ping_idle && app->iface.ip != 0 &&
	    app->ping_target[0] != '\0') {
		settings_ping_start(app);
		app->next_ping = now + 5000;
	}
}

static void
settings_dhcp(settings_app_t *app, const char *command, const char *label)
{
	char shell_command[64];

	if (!app->network_idle) {
		return;
	}
	snprintf(shell_command, sizeof(shell_command), "/usr/bin/dhcpc %s",
		 command);
	app->dhcp_pid = procShell(shell_command);
	if (app->dhcp_pid < 0) {
		app->dhcp_pid = 0;
		settingsError(app, "Cannot start network operation");
		return;
	}
	app->network_idle = 0;
	snprintf(app->dhcp_operation, sizeof(app->dhcp_operation), "%s", label);
	snprintf(app->note, sizeof(app->note), "%s...", label);
}

void
settingsDhcpConnect(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	settings_dhcp(userdata, "acquire", "Connecting");
}

void
settingsDhcpRenew(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	settings_dhcp(userdata, "renew", "Renewing lease");
}

void
settingsDhcpRelease(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	settings_dhcp(userdata, "release", "Releasing lease");
}

void
settingsDhcpStop(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	settings_dhcp(userdata, "stop", "Stopping DHCP");
}

void
settingsDhcpStatus(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	settings_dhcp(userdata, "status", "Refreshing network status");
}

void
settingsPing(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	settings_ping_start(app);
	app->next_ping = app->next_status + 5000;
}

void
settingsDnsMode(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->dns_dirty = 1;
	app->dns_selected = -1;
	app->dns_server[0] = '\0';
	app->dns_model.revision++;
	settings_dns_view(app);
	settingsNote(app, "DNS changes are ready to save.");
}

void
settingsDnsSelect(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	if (!app->dns_automatic && app->dns_selected >= 0 &&
	    (size_t)app->dns_selected < app->dns_count) {
		snprintf(app->dns_server, sizeof(app->dns_server), "%s",
			 app->dns_manual[app->dns_selected]);
	}
	settings_dns_view(app);
}

void
settingsDnsNew(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->dns_selected = -1;
	app->dns_server[0] = '\0';
	app->dns_can_remove = 0;
	(void)libgElemFocus(
	    libgElemFind(libgWindowRoot(app->window), "DnsAddress"));
}

void
settingsDnsAdd(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;
	size_t i, index;
	uint32_t address, previous;

	(void)elem;
	app = userdata;
	if (app->dns_automatic) {
		return;
	}
	if (settings_dns_valid(app->dns_server, &address) != 0) {
		settingsNote(app, "Enter a valid unicast IPv4 DNS address.");
		return;
	}
	index =
	    app->dns_selected >= 0 ? (size_t)app->dns_selected : app->dns_count;
	if (index >= SETTINGS_DNS_MAX) {
		settingsNote(app, "The DNS server list is full.");
		return;
	}
	for (i = 0; i < app->dns_count; i++) {
		if (i != index &&
		    netIpv4Parse(app->dns_manual[i], &previous) == 0 &&
		    address == previous) {
			settingsNote(app,
				     "This DNS server is already in the list.");
			return;
		}
	}
	netIpv4Format(address, app->dns_manual[index],
		      sizeof(app->dns_manual[index]));
	if (index == app->dns_count) {
		app->dns_count++;
	}
	app->dns_selected = (int)index;
	app->dns_dirty = 1;
	app->dns_valid = 1;
	settings_dns_view(app);
	settingsNote(app, "DNS changes are ready to save.");
}

void
settingsDnsRemove(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;
	size_t index;

	(void)elem;
	app = userdata;
	if (!app->dns_can_remove) {
		return;
	}
	index = (size_t)app->dns_selected;
	if (index + 1 < app->dns_count) {
		memmove(app->dns_manual[index], app->dns_manual[index + 1],
			(app->dns_count - index - 1) *
			    sizeof(app->dns_manual[0]));
	}
	app->dns_count--;
	app->dns_selected = -1;
	app->dns_server[0] = '\0';
	app->dns_dirty = 1;
	settings_dns_view(app);
	settingsNote(app, "DNS changes are ready to save.");
}

void
settingsDnsSave(libg_elem_t *elem, void *userdata)
{
	const char *servers[16];
	struct api_reg_value values[2];
	settings_app_t *app;
	void *data;
	size_t i;
	uint32_t size, address;
	int reg, result, count;
	uint8_t automatic;

	(void)elem;
	app = userdata;
	if (!app->dns_automatic && !app->dns_valid) {
		settingsNote(app,
			     "Add servers to replace the invalid DNS list.");
		return;
	}
	if (!app->dns_automatic && app->dns_count == 0) {
		settingsNote(
		    app, "Add at least one DNS server or use automatic DNS.");
		return;
	}
	for (i = 0; i < app->dns_count; i++) {
		if (settings_dns_valid(app->dns_manual[i], &address) != 0) {
			settingsNote(
			    app, "The DNS list contains an invalid address.");
			return;
		}
		servers[i] = app->dns_manual[i];
	}
	data = NULL;
	size = 0;
	if (app->dns_valid &&
	    regPackStrings(servers, app->dns_count, &data, &size) != 0) {
		settingsError(app, "Cannot prepare DNS settings");
		return;
	}
	reg =
	    regOpen("network", "DNS", API_REG_OPEN_RW | API_REG_OPEN_CREATE, 1);
	if (reg < 0) {
		free(data);
		settingsError(app, "Cannot open DNS settings");
		return;
	}
	automatic = app->dns_automatic ? 1 : 0;
	memset(values, 0, sizeof(values));
	count = 0;
	if (app->dns_valid) {
		values[count].name = "Servers";
		values[count].type = API_REG_TYPE_MULTI_STRING;
		values[count].data = data;
		values[count++].size = size;
	}
	values[count].name = "Automatic";
	values[count].type = API_REG_TYPE_BOOL;
	values[count].data = &automatic;
	values[count++].size = sizeof(automatic);
	result = regSetMany(reg, values, count);
	(void)regClose(reg);
	free(data);
	if (result != 0) {
		settingsError(app, "Cannot save DNS settings");
		return;
	}
	app->dns_dirty = 0;
	settingsNote(app,
		     "DNS settings saved. New connections use these servers.");
}
