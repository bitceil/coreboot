/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
DefinitionBlock (
	"dsdt.aml",
	"DSDT",
	ACPI_DSDT_REV_2,
	OEM_ID,
	ACPI_TABLE_CREATOR,
	0x00010001
)
{
	#include <acpi/dsdt_top.asl>
	#include <soc.asl>

	Scope (\_SB.PCI0.LPCB)
	{
		#define SUPERIO_DEV		SIO0
		#define SUPERIO_PNP_BASE	0x4e
		#define NCT6687D_SHOW_SP1
		#define NCT6687D_SHOW_KBC
		#define NCT6687D_SHOW_EC
		#include <superio/nuvoton/nct6687d/acpi/superio.asl>
	}
}
