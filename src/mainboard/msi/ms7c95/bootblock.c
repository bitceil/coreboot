/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpimmio.h>
#include <amdblocks/lpc.h>
#include <bootblock_common.h>
#include <commonlib/helpers.h>
#include <device/pci_ops.h>
#include <device/pnp_ops.h>
#include <soc/southbridge.h>
#include <superio/nuvoton/common/nuvoton.h>
#include <superio/nuvoton/nct6687d/nct6687d.h>
#include <superio/nuvoton/nct6687d/nct6687d_ec.h>
#include <types.h>

#include "dual/dual.h"

#define SIO_PORT	0x4e
#define SIO_DEV		PNP_DEV(SIO_PORT, 0)
#define SERIAL_DEV	PNP_DEV(SIO_PORT, NCT6687D_SP1)
#define EC_IO_BASE	0xa20
#define EC_IO_SIZE	0x10

#define REG_LDN		0x07

/*
 * The vendor firmware does these writes in this order as soon as it runs. Register 0xf0 of the
 * GPIO device selects the group of pins that 0xe0 to 0xe3 belong to. The keyboard controller
 * is left to ramstage.
 */
static const struct {
	uint8_t reg;
	uint8_t keep;
	uint8_t set;
} sio_init[] = {
	{ 0x27, 0xfe, 0x00 },
	{ 0x24, 0xbf, 0x00 },

	{ REG_LDN, 0, NCT6687D_GPIO_0_7 },
	{ 0xf0, 0x00, 0x00 },
	{ 0xe0, 0xbf, 0x40 },
	{ 0xe3, 0xbf, 0x00 },
	{ REG_LDN, 0, NCT6687D_GPIO_8_9_AF },
	{ 0x30, 0xf7, 0x08 },
	{ REG_LDN, 0, NCT6687D_GPIO_0_7 },
	{ 0xf0, 0x00, 0x0b },
	{ 0xe3, 0xdf, 0x20 },
	{ 0x29, 0xfb, 0x00 },
	{ 0x2a, 0xf3, 0x0c },
	{ REG_LDN, 0, NCT6687D_GPIO_8_9_AF },
	{ 0x30, 0xef, 0x10 },
	{ REG_LDN, 0, NCT6687D_GPIO_0_7 },
	{ 0xf0, 0x00, 0x0c },
	{ 0xe3, 0xfb, 0x04 },

	{ REG_LDN, 0, NCT6687D_EC },
	{ 0x61, 0x00, EC_IO_BASE & 0xff },
	{ 0x60, 0x00, EC_IO_BASE >> 8 },
	{ 0x30, 0x00, 0x01 },

	{ REG_LDN, 0, NCT6687D_SLEEP_PWR },
	{ 0x24, 0xe1, 0x18 },
	{ 0xe2, 0x00, 0x07 },
	{ 0xe7, 0x00, 0x88 },
	{ 0xe8, 0x00, 0x07 },

	{ REG_LDN, 0, NCT6687D_P80_UART },
	{ 0xe5, 0x00, 0x0f },
	{ 0x27, 0x3f, 0x40 },
	{ 0x27, 0x39, 0x06 },
	{ 0x29, 0xfd, 0x00 },
};

/* The window of the flash below 4 GiB, 16 MiB as the vendor firmware sets it: start and end. */
#define LPC_ROM_RANGE2		0x6c
#define ROM_WINDOW_16M		0xffffff00

void bootblock_mainboard_early_init(void)
{
	pci_write_config32(PCI_DEV(0, 0x14, 3), LPC_ROM_RANGE2, ROM_WINDOW_16M);

	/* The Super I/O runs on this clock. */
	misc_write32(MISC_CLK_CNTL1, misc_read32(MISC_CLK_CNTL1) | BP_X48M0_OUTPUT_EN);

	lpc_enable_sio_decode(LPC_SELECT_SIO_4E4F);
	if (CONFIG(CONSOLE_SERIAL))
		lpc_enable_decode(DECODE_ENABLE_SERIAL_PORT0);
	lpc_set_wideio_range(EC_IO_BASE, EC_IO_SIZE);

	nuvoton_pnp_enter_conf_state(SIO_DEV);
	for (size_t i = 0; i < ARRAY_SIZE(sio_init); i++) {
		uint8_t value = sio_init[i].set;

		if (sio_init[i].keep)
			value |= pnp_read_config(SIO_DEV, sio_init[i].reg) & sio_init[i].keep;
		pnp_write_config(SIO_DEV, sio_init[i].reg, value);
	}
	nuvoton_pnp_exit_conf_state(SIO_DEV);

	nct6687d_ec_and_or_page(EC_IO_BASE, 0, 0x34, 0xc0, 0x00);

	if (CONFIG(CONSOLE_SERIAL))
		nuvoton_enable_serial(SERIAL_DEV, CONFIG_TTYS0_BASE);
}

void bootblock_mainboard_init(void)
{
	if (!CONFIG(MS7C95_DUAL))
		return;

	start_new_record();
	hang_guard_start();
}
