/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * How far a start got, in CMOS bank 1. The vendor firmware's code has no fixed use for these
 * bytes, so they can be read after a failed start (tools/ms7c95_boot.py). Loading a profile in its
 * setup overwrites them.
 *   0xe9     how far the boot got, one bit per enum milestone 0-7
 *   0xea     what was found, bits 8-10
 *   0xeb     CPU threads that answered
 *   0xed     magic 0xb5
 *   0xf2     magic 0xcb
 *   0xf3     next slot (0-11)
 *   0xf4-ff  the last 12 POST codes
 *
 * Used by others and never written here: 0x04-0x07 AMD's memory training, 0xc0-0xe0 (0xd0 is the
 * DRAM voltage), 0xe7, 0xec, 0xee and 0xef the vendor firmware. 0x0d: see ram.c. 0xe3-0xe6 and
 * 0xe8 belong to the boot switch.
 */

#include <arch/io.h>
#include <bootstate.h>
#include <console/console.h>
#include <cpu/x86/mp.h>
#include <device/device.h>
#include <smp/atomic.h>
#include <static.h>
#include <types.h>

#include "dual.h"

#define MILESTONES		0xe9
#define THREADS			0xeb
#define MILESTONES_MAGIC	0xed
#define  MILESTONES_VALID	0xb5

#define CODES_MAGIC		0xf2
#define  CODES_VALID		0xcb
#define CODES_NEXT		0xf3
#define CODES			0xf4
#define  NUM_CODES		12

/* Port 0x72 takes the full index, port 0x70 reaches bank 0 only. */
uint8_t cmos_bank1_read(uint8_t idx)
{
	outb(idx, 0x72);
	return inb(0x73);
}

void cmos_bank1_write(uint8_t idx, uint8_t value)
{
	outb(idx, 0x72);
	outb(value, 0x73);
}

static void set_milestone(enum milestone milestone)
{
	const uint8_t idx = MILESTONES + milestone / 8;

	cmos_bank1_write(idx, cmos_bank1_read(idx) | 1 << (milestone % 8));
}

/* Print the record of the last start and begin a new one. */
void start_new_record(void)
{
	const uint8_t next = cmos_bank1_read(CODES_NEXT);

	if (cmos_bank1_read(MILESTONES_MAGIC) == MILESTONES_VALID)
		printk(BIOS_INFO, "Previous boot: progress %02x, found %02x, %u CPU threads\n",
		       cmos_bank1_read(MILESTONES), cmos_bank1_read(MILESTONES + 1),
		       cmos_bank1_read(THREADS));

	if (cmos_bank1_read(CODES_MAGIC) == CODES_VALID && next < NUM_CODES) {
		printk(BIOS_INFO, "Previous POST codes (oldest first):");
		for (size_t i = 0; i < NUM_CODES; i++)
			printk(BIOS_INFO, " %02x",
			       cmos_bank1_read(CODES + (next + i) % NUM_CODES));
		printk(BIOS_INFO, "\n");
	}

	for (size_t i = 0; i < NUM_CODES; i++)
		cmos_bank1_write(CODES + i, 0);
	cmos_bank1_write(CODES_NEXT, 0);
	cmos_bank1_write(CODES_MAGIC, CODES_VALID);

	cmos_bank1_write(MILESTONES, BIT(MS_BOOTBLOCK));
	cmos_bank1_write(MILESTONES + 1, 0);
	cmos_bank1_write(THREADS, 0);
	cmos_bank1_write(MILESTONES_MAGIC, MILESTONES_VALID);
}

void mainboard_post(uint8_t value)
{
	static bool stage_marked;

	if (ENV_SMM)
		return;

	if (!stage_marked && !ENV_BOOTBLOCK)
		set_milestone(ENV_RAMSTAGE ? MS_RAMSTAGE : MS_ROMSTAGE);
	stage_marked = true;

	const uint8_t next = cmos_bank1_read(CODES_NEXT) % NUM_CODES;

	cmos_bank1_write(CODES + next, value);
	cmos_bank1_write(CODES_NEXT, (next + 1) % NUM_CODES);
}

#if ENV_RAMSTAGE
static atomic_t threads;

static void count_thread(void *unused)
{
	atomic_inc(&threads);
}

static void mark_device_behind(const struct device *bridge, enum milestone milestone)
{
	if (!is_dev_enabled(bridge) || !bridge->downstream)
		return;
	for (const struct device *dev = bridge->downstream->children; dev; dev = dev->sibling)
		if (dev->enabled)
			set_milestone(milestone);
}

static void record_devices(void *unused)
{
	set_milestone(MS_DEVICES_READY);
	mark_device_behind(DEV_PTR(gpp_bridge_3_1), MS_SLOT_DEVICE);
	mark_device_behind(DEV_PTR(gpp_bridge_1_1), MS_M2_DEVICE);
	mark_device_behind(DEV_PTR(gpp_bridge_1_2), MS_CHIPSET_DEVICE);

	if (mp_run_on_all_cpus_synchronously(count_thread, NULL) != CB_SUCCESS)
		printk(BIOS_ERR, "Not every CPU thread answered\n");
	cmos_bank1_write(THREADS, atomic_read(&threads));
	printk(BIOS_INFO, "%d CPU threads answered\n", atomic_read(&threads));
}

static void mark(void *milestone)
{
	set_milestone((uintptr_t)milestone);
}

BOOT_STATE_INIT_ENTRY(BS_DEV_ENUMERATE, BS_ON_EXIT, mark, (void *)MS_PCI_ENUMERATED);
BOOT_STATE_INIT_ENTRY(BS_DEV_INIT, BS_ON_EXIT, record_devices, NULL);
BOOT_STATE_INIT_ENTRY(BS_WRITE_TABLES, BS_ON_EXIT, mark, (void *)MS_TABLES_WRITTEN);
BOOT_STATE_INIT_ENTRY(BS_PAYLOAD_LOAD, BS_ON_EXIT, mark, (void *)MS_PAYLOAD_LOADED);
BOOT_STATE_INIT_ENTRY(BS_PAYLOAD_BOOT, BS_ON_ENTRY, mark, (void *)MS_PAYLOAD_START);
#endif
