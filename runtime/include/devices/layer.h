/**
 *    Name:        layer.h
 *    Description: the devices' layer: what the game reads and writes outside its memories, by device and offset
 *    Version:     0.1.0
 *    Created:     18-12-2026
 *    Modified:    18-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The decompiled game (src/) reads its controls and writes its lamps, its LCDs, its timers, its link, its colours
 *    through this layer: a device by its number (src/ram.h's enum device) and a place in it by its offset. A
 *    register the game names (enum device_register) is its place. No address is in it: where a device is, and what it
 *    does with a value, is the back-end's. runtime/src/devices.c is the PC's; a port writes its own.
 */
#ifndef DEVICES_LAYER_H
#define DEVICES_LAYER_H

#include <stdint.h>

/* A place in a device (ram.h's enum device): its number and the offset in it. A place moved within its device, or with
   its low byte or halfword replaced (IN_PAGE, LINKED), is a place in the same device */
#define DEVICE_PLACE(device, offset) (((uint32_t)(device) << 16) | (uint32_t)(offset))
/* the place at the same offset as 'place' in another device (the same colour in the first screen's palette) */
#define PLACE_IN(device, place) DEVICE_PLACE(device, (place) & 0xFFFFu)
/* the place at 'offset' in the device 'place' is in (its low halfword replaced: a colour block's place in the
   screen's palette) */
#define PLACE_AT(place, offset) (((place) & 0xFFFF0000u) | (uint32_t)(offset))
/* the place of a register (enum device_register: each is its place), where the code works a place out from one */
#define register_place(name) ((uint32_t)(name))

/* A read or a write of 1, 2 or 4 bytes at a place (a halfword or a word its low byte first); one at a place no device
   has stops the program */
uint8_t device_read8_at(uint32_t place);
uint16_t device_read16_at(uint32_t place);
uint32_t device_read32_at(uint32_t place);
void device_write8_at(uint32_t place, uint8_t data);
void device_write16_at(uint32_t place, uint16_t data);
void device_write32_at(uint32_t place, uint32_t data);

/* ... and of a register, by its name */
#define device_read8(name)         device_read8_at(register_place(name))
#define device_read16(name)        device_read16_at(register_place(name))
#define device_read32(name)        device_read32_at(register_place(name))
#define device_write8(name, data)  device_write8_at(register_place(name), data)
#define device_write16(name, data) device_write16_at(register_place(name), data)
#define device_write32(name, data) device_write32_at(register_place(name), data)

#endif
