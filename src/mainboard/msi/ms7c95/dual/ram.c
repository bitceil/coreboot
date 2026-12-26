/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * Keeps AMD's saved memory training in use. Nothing here changes a memory setting.
 *
 * AMD's ABL runs before the first x86 instruction. It takes the training from flash instead of
 * repeating it if the firmware confirmed the last start in CMOS byte 0x0d. ABL sets the
 * "restoring" bit before it restores, so a start that hangs there is followed by a full training.
 * That one clears the byte: then the copy in flash is out of date, and only the vendor firmware
 * renews it.
 */

#include <amdblocks/smn.h>
#include <bootstate.h>
#include <console/console.h>
#include <types.h>

#include "dual.h"

#define CMOS_ABL_TRAINING	0x0d
#define   TRAINING_RESTORING	BIT(0)
#define   TRAINING_SAVED	BIT(2)

#define UMC_DRAM_CONFIG(ch)	(0x50200 + (ch) * 0x100000)
#define UMC_RATIO_MASK		0x7f

static void confirm_training(void)
{
	const uint8_t state = cmos_bank1_read(CMOS_ABL_TRAINING);

	if (state & TRAINING_SAVED)
		cmos_bank1_write(CMOS_ABL_TRAINING, state & ~TRAINING_RESTORING);
	printk(BIOS_INFO, "RAM: %s, training state %02x -> %02x\n",
	       state & TRAINING_SAVED ? "training from flash" : "fully trained",
	       state, cmos_bank1_read(CMOS_ABL_TRAINING));
}

static void report_ram(void *unused)
{
	const unsigned int a = smn_read32(UMC_DRAM_CONFIG(0)) & UMC_RATIO_MASK;
	const unsigned int b = smn_read32(UMC_DRAM_CONFIG(1)) & UMC_RATIO_MASK;

	printk(BIOS_INFO, "RAM: DDR4-%u/%u\n", a * 200 / 3, b * 200 / 3);
	confirm_training();
}
BOOT_STATE_INIT_ENTRY(BS_WRITE_TABLES, BS_ON_ENTRY, report_ram, NULL);
