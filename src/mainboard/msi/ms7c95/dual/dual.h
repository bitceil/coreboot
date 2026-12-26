/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef MS7C95_DUAL_H
#define MS7C95_DUAL_H

#include <types.h>

/* One bit each in CMOS bank 1, 0xe9 (how far the boot got) and 0xea (what was found). */
enum milestone {
	MS_BOOTBLOCK,
	MS_ROMSTAGE,
	MS_RAMSTAGE,
	MS_PCI_ENUMERATED,
	MS_DEVICES_READY,
	MS_TABLES_WRITTEN,
	MS_PAYLOAD_LOADED,
	MS_PAYLOAD_START,

	MS_SLOT_DEVICE,
	MS_M2_DEVICE,
	MS_CHIPSET_DEVICE,
};

uint8_t cmos_bank1_read(uint8_t idx);
void cmos_bank1_write(uint8_t idx, uint8_t value);
void start_new_record(void);
void hang_guard_start(void);

#endif
