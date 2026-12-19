/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Boardregister der HP Vectra VE 5 Series 3 (D4051).
 */
#ifndef EMU_HP_VECBOARD_H
#define EMU_HP_VECBOARD_H

extern const device_t hp_vecboard_device;
extern uint32_t       hp_vecboard_gpio(uint8_t write, uint32_t val);

/* Steht in sis_5511_h2p.c (Software-SMI-Status des SiS 5511). */
extern uint8_t        sis_5511_smi_status(void);

#endif /* EMU_HP_VECBOARD_H */
