/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/cpu.h>
#include <amdblocks/smn.h>
#include <console/console.h>
#include <cpu/amd/mtrr.h>
#include <cpu/x86/cache.h>
#include <cpu/x86/msr.h>
#include <cpu/x86/mtrr.h>
#include <cpu/x86/smm.h>
#include <lib.h>
#include <soc/cpu.h>
#include <string.h>
#include <types.h>
#include "ap_reset.h"

#define MAX_CCDS			2
#define SMU_PWR(ccd, reg)		(0x30081000 + ((ccd) << 25) + (reg))
#define THREAD_ENABLE			0x18
#define THREAD_CONFIGURATION		0x1c
#define  SMT_DISABLE			BIT(8)
#define CORE_ENABLE			0x24

/* APs start at the end of the image that the PSP copied to DRAM, as the BSP did. */
#define AP_RESET_CODE_END		CONFIG_VERMEER_RESET_CODE_END

/* See ap_reset.S */
extern struct {
	uint32_t index;
	msr_t value;
} __packed ap_reset_msrs[AP_RESET_MSR_COUNT];
extern const uint8_t ap_reset_code[], ap_reset_code_end[];
_Static_assert(SIPI_VECTOR_BASE == SMM_DEFAULT_BASE, "Wrong SIPI vector");

/*
 * mp_init only loads the MTRRs, but it does so from memory below 1 MiB, which an AP can't
 * access before its fixed MTRR sends that range to DRAM.
 */
static void prepare_ap_reset_code(void)
{
	const size_t size = ap_reset_code_end - ap_reset_code;
	msr_t syscfg;

	fixed_mtrrs_expose_amd_rwdram();
	syscfg = rdmsr(SYSCFG_MSR);
	ap_reset_msrs[0].index = SYSCFG_MSR;
	ap_reset_msrs[0].value = syscfg;
	ap_reset_msrs[1].index = MTRR_FIX_64K_00000;
	ap_reset_msrs[1].value = rdmsr(MTRR_FIX_64K_00000);
	fixed_mtrrs_hide_amd_rwdram();

	ap_reset_msrs[2].index = TOP_MEM_MSR;
	ap_reset_msrs[2].value = rdmsr(TOP_MEM_MSR);
	ap_reset_msrs[3].index = TOP_MEM2_MSR;
	ap_reset_msrs[3].value = rdmsr(TOP_MEM2_MSR);

	syscfg.lo &= ~SYSCFG_MSR_MtrrFixDramModEn;
	ap_reset_msrs[4].index = SYSCFG_MSR;
	ap_reset_msrs[4].value = syscfg;

	memcpy((void *)(AP_RESET_CODE_END - size), ap_reset_code, size);
	wbinvd();
}

/* On Zen 3 an AP stays in reset, deaf to INIT and SIPI, until its bit is set in the SMU. */
enum cb_err soc_amd_mp_start_aps(int ap_count)
{
	int started = 0;

	prepare_ap_reset_code();

	for (uint32_t ccd = 0; ccd < MAX_CCDS; ccd++) {
		const uint32_t config = smn_read32(SMU_PWR(ccd, THREAD_CONFIGURATION));
		if (!config || config == UINT32_MAX)
			continue;

		/* Threads are numbered without gaps for cores that are fused off. */
		const uint32_t cores = smn_read32(SMU_PWR(ccd, CORE_ENABLE)) & 0xff;
		const unsigned int threads = popcnt(cores) * (config & SMT_DISABLE ? 1 : 2);
		uint32_t aps = BIT(threads) - 1;

		/* The BSP is thread 0. */
		if (ccd == 0)
			aps &= ~BIT(0);

		smn_write32(SMU_PWR(ccd, THREAD_ENABLE), aps);
		started += popcnt(aps);
	}

	if (started != ap_count)
		printk(BIOS_WARNING, "Started %d of %d APs\n", started, ap_count);
	return CB_SUCCESS;
}

void soc_amd_post_mp_init(void)
{
	vermeer_start_power_management();
	vermeer_init_cppc();
}
