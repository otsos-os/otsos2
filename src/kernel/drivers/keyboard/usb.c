/* !DEFINES!

$define %type usb_keyboard_t as HID reports and character queue
$define %type keyboard_driver_t as registered keyboard operations

$define %func usb_keyboard_has as function with args const u8 *report, u8
usage
$define %func usb_keyboard_publish as procedure with args usb_keyboard_t
*keyboard, u8 usage, u32 mods, u32 flags
$define %func usb_keyboard_complete as procedure with args usb_device_t *usb,
void *buffer, u32 length, int status, void *arg
$define %func usb_keyboard_probe as function with args device_t dev
$define %func usb_keyboard_handler as procedure with args void
$define %func usb_keyboard_getchar as function with args void
$define %func usb_keyboard_attach as function with args device_t dev

$define %func usb_keyboard_detach as function with args device_t

*/
/* !SPACE!

$space %internal usb_keyboard_has
$space %internal usb_keyboard_publish
$space %internal usb_keyboard_complete
$space %internal usb_keyboard_probe
$space %internal usb_keyboard_handler
$space %internal usb_keyboard_getchar
$space %internal usb_keyboard_attach

$space %internal usb_keyboard_detach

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

#include <kernel/drivers/HID/hid.h>
#include <kernel/drivers/keyboard/keyboard.h>
#include <kernel/drivers/keyboard/keycodes.h>
#include <kernel/drivers/keyboard/keymap.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/mm/kmem.h>
typedef struct usb_keyboard {
	struct usb_keyboard *next;
	hid_interface_t	*hid;
	u8		previous[8], buffer[64];
	char		cbuffer[64];
	u8		chead, ctail;
} usb_keyboard_t;
static usb_keyboard_t	*usb_keyboard_state;
static keyboard_driver_t usb_keyboard_kbd_driver;
static int
usb_keyboard_has(const u8 *report, u8 usage)
{
	u8	index;

	for (index = 2; index < 8; index++) {
		if (report[index] == usage) {
			return (1);
		}
	}
	return (0);
}
static void
usb_keyboard_publish(usb_keyboard_t *keyboard, u8 usage, u32 mods,
    u32 flags)
{
	u32	ch;
	u8	next;

	ch = (flags & KEY_EVENT_PRESS) ? keymap_ascii(usage, mods) : 0;
	if (!kbd_event_put(usage, usage, flags, mods, ch) || ch == 0) {
		return;
	}
	next = (keyboard->chead + 1) % sizeof(keyboard->cbuffer);
	if (next != keyboard->ctail) {
		keyboard->cbuffer[keyboard->chead] = (char)ch;
		keyboard->chead = next;
	}
	keyboard_char_put(&usb_keyboard_kbd_driver, (char)ch);
}

static void
usb_keyboard_complete(usb_device_t *usb, void *buffer, u32 length,
    int status, void *arg)
{
	usb_keyboard_t	*keyboard;
	u32		mods;
	int		active, current, previous;
	u8		usage;

	(void)usb;
	(void)buffer;
	keyboard = arg;
	mods = 0;
	active = keyboard_driver_is_active(&usb_keyboard_kbd_driver);
	if (status == 0 && length >= 8) {
		if (active) {
			if (keyboard->buffer[0] & 0x11) {
				mods |= MOD_CTRL;
			}
			if (keyboard->buffer[0] & 0x22) {
				mods |= MOD_SHIFT;
			}
			if (keyboard->buffer[0] & 0x44) {
				mods |= MOD_ALT;
			}
			for (usage = 4; usage < 0xE0; usage++) {
				current = usb_keyboard_has(keyboard->buffer, usage);
				previous = usb_keyboard_has(keyboard->previous,
				    usage);
				if (current && !previous) {
					usb_keyboard_publish(keyboard, usage, mods,
					    KEY_EVENT_PRESS);
				}
				if (!current && previous) {
					usb_keyboard_publish(keyboard, usage, mods,
					    KEY_EVENT_RELEASE);
				}
			}
		}
		memcpy(keyboard->previous, keyboard->buffer,
		    sizeof(keyboard->previous));
	}
	(void)hid_interrupt_submit(keyboard->hid, keyboard->buffer, 8,
	    usb_keyboard_complete, keyboard);
	if (active) {
		keyboard_common_handler();
	}
}

static int
usb_keyboard_probe(device_t dev)
{
	usb_interface_t	*usb;

	usb = usb_interface_get(dev);
	return (usb != NULL && usb->class_code == USB_CLASS_HID &&
	    usb->subclass == 1 && usb->protocol == 1 ? 100 : -1);
}
static void
usb_keyboard_handler(void)
{
}
static char
usb_keyboard_getchar(void)
{
	usb_keyboard_t	*keyboard;
	char		c;

	keyboard = usb_keyboard_state;
	if (keyboard == NULL || keyboard->chead == keyboard->ctail) {
		return (0);
	}
	c = keyboard->cbuffer[keyboard->ctail];
	keyboard->ctail = (keyboard->ctail + 1) % sizeof(keyboard->cbuffer);
	return (c);
}
static keyboard_driver_t usb_keyboard_kbd_driver = {
	.name		= "USB Keyboard",
	.handler	= usb_keyboard_handler,
	.getchar	= usb_keyboard_getchar,
};
static int
usb_keyboard_attach(device_t dev)
{
	usb_keyboard_t *keyboard;
	hid_interface_t *hid;

	hid = hid_interface_get(dev);
	if (hid == NULL) {
		return (-1);
	}
	if (hid_set_boot_protocol(hid) != 0) {
		kmem_free(hid);
		return (-1);
	}
	keyboard = kmem_calloc(1, sizeof(*keyboard));
	if (keyboard == NULL) {
		kmem_free(hid);
		return (-1);
	}
	keyboard->hid = hid;
	if (keyboard_register_driver(&usb_keyboard_kbd_driver) != 0) {
		kmem_free(keyboard);
		kmem_free(hid);
		return (-1);
	}
	if (hid_interrupt_submit(hid, keyboard->buffer, 8,
	    usb_keyboard_complete, keyboard) != 0) {
		if (usb_keyboard_state == NULL) {
			(void)keyboard_unregister_driver(&usb_keyboard_kbd_driver);
		}
		kmem_free(keyboard);
		kmem_free(hid);
		return (-1);
	}
	keyboard->next = usb_keyboard_state;
	usb_keyboard_state = keyboard;
	device_set_softc(dev, keyboard);
	return (0);
}

static int
usb_keyboard_detach(device_t dev)
{
	usb_keyboard_t *keyboard, **link;
	int error;

	keyboard = device_get_softc(dev);
	if (keyboard == NULL) {
		return (0);
	}
	error = hid_interface_release(keyboard->hid);
	if (error != 0) {
		return (error);
	}
	link = &usb_keyboard_state;
	while (*link != NULL && *link != keyboard) {
		link = &(*link)->next;
	}
	if (*link != NULL) {
		*link = keyboard->next;
	}
	if (usb_keyboard_state == NULL) {
		(void)keyboard_unregister_driver(&usb_keyboard_kbd_driver);
	}
	device_set_softc(dev, NULL);
	kmem_free(keyboard);
	return (0);
}

static devclass_t usb_keyboard_devclass = {
	.name		= "usb_keyboard",
	.maxunit	= USB_MAX_DEVICES,
};
static driver_t usb_keyboard_driver = {
	.name		= "usb_keyboard",
	.probe		= usb_keyboard_probe,
	.attach		= usb_keyboard_attach,
	.detach		= usb_keyboard_detach,
};
DRIVER_MODULE(usb_keyboard, usb, usb_keyboard_driver, usb_keyboard_devclass,
    NEWBUS_PASS_LATE, NEWBUS_ORDER_MIDDLE);
