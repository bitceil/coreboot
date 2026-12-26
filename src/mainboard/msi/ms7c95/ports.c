/* SPDX-License-Identifier: GPL-2.0-only */

#include <commonlib/helpers.h>
#include <device/pci_def.h>
#include <soc/dxio.h>

static const struct vermeer_pcie_port ports[] = {
	{	/* PCI_E1 */
		.first_lane = 16,
		.last_lane = 31,
		.devfn = PCI_DEVFN(3, 1),
		.reset_gpio = GPIO_136,
	},
	{	/* M2_1 */
		.first_lane = 0,
		.last_lane = 3,
		.devfn = PCI_DEVFN(1, 1),
		.reset_gpio = GPIO_138,
	},
	{	/* B550 */
		.first_lane = 8,
		.last_lane = 11,
		.devfn = PCI_DEVFN(1, 2),
		.reset_gpio = GPIO_140,
		.chipset = true,
	},
};

const struct vermeer_pcie_port *mainboard_get_pcie_ports(size_t *count)
{
	*count = ARRAY_SIZE(ports);
	return ports;
}
