/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpi.h>
#include <amdblocks/amd_pci_util.h>
#include <amdblocks/gpio.h>
#include <commonlib/helpers.h>
#include <device/device.h>
#include <gpio.h>
#include <types.h>

/* The vendor firmware's settings. Pins whose purpose is unknown have no comment. */
static const struct soc_amd_gpio gpio_table[] = {
	PAD_GPI(GPIO_3, PULL_NONE),
	PAD_GPI(GPIO_4, PULL_NONE),
	PAD_GPO(GPIO_5, HIGH),
	PAD_GPI(GPIO_6, PULL_NONE),
	PAD_GPI(GPIO_8, PULL_NONE),
	PAD_GPO(GPIO_9, HIGH),
	PAD_NF(GPIO_16, USB_OC0_L, PULL_NONE),
	PAD_GPI(GPIO_17, PULL_NONE),
	PAD_GPI(GPIO_22, PULL_NONE),
	PAD_NF(GPIO_23, AC_PRES, PULL_NONE),
	PAD_NFO(GPIO_26, PCIE_RST_L, HIGH),	/* Common reset, besides the three below */
	PAD_GPI(GPIO_40, PULL_NONE),
	PAD_GPI(GPIO_86, PULL_NONE),
	PAD_GPI(GPIO_89, PULL_NONE),
	PAD_NF(GPIO_91, SPKR, PULL_NONE),
	PAD_NF(GPIO_92, CLK_REQ0_L, PULL_UP),
	PAD_NF(GPIO_115, CLK_REQ1_L, PULL_UP),
	PAD_NF(GPIO_116, CLK_REQ2_L, PULL_UP),
	PAD_NF(GPIO_130, SATA_ACT_L, PULL_NONE),
	PAD_NF(GPIO_131, CLK_REQ3_L, PULL_UP),
	PAD_NF(GPIO_132, CLK_REQ4_L, PULL_UP),
	PAD_GPO(GPIO_135, HIGH),		/* High for Matisse and Vermeer only */
	PAD_GPO(GPIO_136, LOW),			/* PCI_E1 reset */
	PAD_GPO(GPIO_137, HIGH),
	PAD_GPO(GPIO_138, LOW),			/* M2_1 reset */
	PAD_GPO(GPIO_140, HIGH),		/* B550 reset */
	PAD_GPO(GPIO_141, HIGH),
	PAD_GPO(GPIO_143, HIGH),
};

static const struct fch_irq_routing fch_irq_map[] = {
	{ PIRQ_A,	12,		PIRQ_NC },
	{ PIRQ_B,	14,		PIRQ_NC },
	{ PIRQ_C,	15,		PIRQ_NC },
	{ PIRQ_D,	12,		PIRQ_NC },
	{ PIRQ_E,	14,		PIRQ_NC },
	{ PIRQ_F,	15,		PIRQ_NC },
	{ PIRQ_G,	12,		PIRQ_NC },
	{ PIRQ_H,	14,		PIRQ_NC },

	{ PIRQ_SCI,	ACPI_SCI_IRQ,	ACPI_SCI_IRQ },
	{ PIRQ_SATA,	PIRQ_NC,	PIRQ_NC },
	{ PIRQ_GPIO,	11,		11 },
	{ PIRQ_I2C0,	PIRQ_NC,	PIRQ_NC },
	{ PIRQ_I2C1,	PIRQ_NC,	PIRQ_NC },
	{ PIRQ_I2C2,	PIRQ_NC,	PIRQ_NC },
	{ PIRQ_I2C3,	PIRQ_NC,	PIRQ_NC },
	{ PIRQ_UART0,	PIRQ_NC,	PIRQ_NC },
	{ PIRQ_UART1,	PIRQ_NC,	PIRQ_NC },

	/* The MISC registers are not interrupt numbers */
	{ PIRQ_MISC,	0xfa,		0x00 },
	{ PIRQ_MISC0,	0x91,		0x00 },
};

const struct fch_irq_routing *mb_get_fch_irq_mapping(size_t *length)
{
	*length = ARRAY_SIZE(fch_irq_map);
	return fch_irq_map;
}

static void mainboard_init(void *chip_info)
{
	gpio_configure_pads(gpio_table, ARRAY_SIZE(gpio_table));
}

struct chip_operations mainboard_ops = {
	.init = mainboard_init,
};
