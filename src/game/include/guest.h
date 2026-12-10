/*
 * Guest addresses: how overrides keep a host pointer in a 32-bit slot that other
 * units read in place (src/formats/retail_data.c). The game stores pointers in u32
 * fields of retail-shaped records; on a 64-bit host the record keeps retail's layout
 * and the slot holds a 32-bit stand-in for the pointer instead. A heap block in MEM1
 * becomes 0x90000000 plus its offset in MEM1; retail data and functions become their
 * retail addresses, so a slot reads like the console's in a debugger. NULL is 0.
 * Converting a host address outside both stops the game with a message.
 */

#ifndef SKIES_OVERRIDE_GUEST_H
#define SKIES_OVERRIDE_GUEST_H

/* A 32-bit slot holding a guest address, where retail declares a pointer. */
typedef unsigned int GuestPtr;

extern unsigned int skies_guest_address(const void *host);
extern void *skies_host_address(unsigned int guest);

#define GUEST(pointer) skies_guest_address(pointer)
#define HOST(address) skies_host_address(address)

#endif
