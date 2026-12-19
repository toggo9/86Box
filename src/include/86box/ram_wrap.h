/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Definitions for the RAM wrap-around emulation.
 */
#ifndef EMU_RAM_WRAP_H
#define EMU_RAM_WRAP_H

/* Use with device_add_params(&ram_wrap_device, (void *) <limit in MB>). */
extern const device_t ram_wrap_device;

#endif /*EMU_RAM_WRAP_H*/
