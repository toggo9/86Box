/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          DRAM row decoding while the BIOS sizes the rows.
 *
 * Authors: Michael Pratte, <mpratte@makefox.group>
 *
 *          Copyright 2026 Michael Pratte.
 */
#ifndef EMU_DRB_PROBE_H
#define EMU_DRB_PROBE_H

/* Use with device_add_params(&drb_probe_device, (void *) <DRB unit in MB>). */
extern const device_t drb_probe_device;

/* Called by the chipset for every write to a DRB (row 0-7). */
extern void drb_probe_write(uint8_t row, uint8_t val);

#endif /*EMU_DRB_PROBE_H*/
