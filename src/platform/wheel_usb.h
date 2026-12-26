/*
 * KonamiStation - force feedback on a Logitech G29 (switch on PS4), sent straight to the wheel over FreeBSD's usbfs
 * (Supermodel-PS5's Src/OSD/PS5/PS5WheelUsb.h). Called from the wheel's thread only (wheel.c).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WHEEL_USB_H
#define WHEEL_USB_H

/* Finds the G29 among the console's USB devices and readies its output endpoint: 0, or -1 (the reason logged) */
int wheel_usb_open(void);
void wheel_usb_close(void);

/* Each: 0 when the wheel took the command, else a USB error or -errno. */
int wheel_usb_force(int level);       /* a constant force, -127 to 127 (0 stops it) */
int wheel_usb_spring(unsigned pct);   /* the centring spring, 0 (off) to 100 % */
int wheel_usb_leds(unsigned count);   /* the RPM lights: 0 to 5 lit */

#endif
