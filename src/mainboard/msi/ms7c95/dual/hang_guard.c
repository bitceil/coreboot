/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * Every reset leads back to the vendor BIOS. If a start hangs, the FCH watchdog does that reset
 * after four minutes, so nobody has to be at the reset button. Linux's sp5100_tco driver stops
 * the watchdog when it loads. In the "always" mode of the boot switch it stays off: a boot menu
 * may wait as long as it likes.
 */

#include <amdblocks/acpimmio.h>
#include <console/console.h>
#include <device/mmio.h>
#include <types.h>

#include "dual.h"

/* CMOS bytes of the boot switch in the vendor BIOS */
#define SWITCH_MAGIC		0xe3
#define  SWITCH_VALID		0x5c
#define SWITCH_MODE		0xe4
#define SWITCH_MODE_INVERTED	0xe5
#define  MODE_ALWAYS		3

#define GUARD_SECONDS		240

/* Names as in Linux's sp5100_tco.h */
#define EFCH_PM_DECODEEN		0x00
#define  EFCH_PM_DECODEEN_WDT_TMREN	BIT(7)
#define EFCH_PM_DECODEEN3		0x03
#define  EFCH_PM_WATCHDOG_DISABLE	(BIT(3) | BIT(2))
#define  EFCH_PM_DECODEEN_SECOND_RES	(BIT(1) | BIT(0))

#define WDT_CONTROL		0x00
#define  WDT_START		BIT(0)
#define  WDT_FIRED		BIT(1)
#define  WDT_POWER_OFF		BIT(2)	/* 0: reset */
#define  WDT_DISABLED		BIT(3)
#define  WDT_TRIGGER		BIT(7)
#define WDT_COUNT		0x04

static bool always_coreboot(void)
{
	return cmos_bank1_read(SWITCH_MAGIC) == SWITCH_VALID &&
	       cmos_bank1_read(SWITCH_MODE) == MODE_ALWAYS &&
	       cmos_bank1_read(SWITCH_MODE_INVERTED) == (uint8_t)~MODE_ALWAYS;
}

void hang_guard_start(void)
{
	if (always_coreboot())
		return;

	pm_write8(EFCH_PM_DECODEEN3, (pm_read8(EFCH_PM_DECODEEN3) & ~EFCH_PM_WATCHDOG_DISABLE) |
				     EFCH_PM_DECODEEN_SECOND_RES);
	pm_write8(EFCH_PM_DECODEEN, pm_read8(EFCH_PM_DECODEEN) | EFCH_PM_DECODEEN_WDT_TMREN);

	uint32_t control = read32(acpimmio_wdt + WDT_CONTROL);

	if (control & WDT_DISABLED) {
		printk(BIOS_WARNING, "Hang guard: no watchdog (%08x)\n", control);
		return;
	}

	control &= ~(WDT_START | WDT_POWER_OFF | WDT_TRIGGER);
	write32(acpimmio_wdt + WDT_CONTROL, control);
	write32(acpimmio_wdt + WDT_COUNT, GUARD_SECONDS);
	control = (control & ~WDT_FIRED) | WDT_START;
	write32(acpimmio_wdt + WDT_CONTROL, control);
	write32(acpimmio_wdt + WDT_CONTROL, control | WDT_TRIGGER);
	printk(BIOS_INFO, "Hang guard: control %08x count %u\n",
	       read32(acpimmio_wdt + WDT_CONTROL), read32(acpimmio_wdt + WDT_COUNT));
}
