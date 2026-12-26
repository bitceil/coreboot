## SPDX-License-Identifier: GPL-2.0-only

bootblock-y += bootblock.c

ramstage-y += mainboard.c
ramstage-y += ports.c

subdirs-$(CONFIG_MS7C95_DUAL) += dual
