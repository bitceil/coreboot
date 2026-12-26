## SPDX-License-Identifier: GPL-2.0-only

all-y += crumbs.c
bootblock-y += hang_guard.c
ramstage-y += ram.c

# The boot switch copies this to its place in DRAM and starts it at its last 16 bytes. The AMD
# firmware stays where the vendor put it.
$(objcbfs)/bootblock.bin: $(objcbfs)/bootblock_fixed_data.elf
	$(OBJCOPY_bootblock) -O binary -R .data -R .bss $< $@

add_bootblock = $(CBFSTOOL) $(1) write -u -r BIOS_BIN -f $(2) --fill-upward
