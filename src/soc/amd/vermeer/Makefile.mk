# SPDX-License-Identifier: BSD-3-Clause

ifeq ($(CONFIG_SOC_AMD_VERMEER),y)

# Beware that all-y also adds the compilation unit to verstage on PSP
all-y		+= aoac.c
all-y		+= i2c.c

# all_x86-y adds the compilation unit to all stages that run on the x86 cores
all_x86-y	+= ../picasso/gpio.c
all_x86-y	+= ../picasso/uart.c

bootblock-y	+= ../picasso/early_fch.c

romstage-y	+= romstage.c

ramstage-y	+= acpi.c
ramstage-y	+= ap_reset.S
ramstage-y	+= apob.c
ramstage-y	+= chip.c
ramstage-y	+= cppc.c
ramstage-y	+= cpu.c
ramstage-y	+= dmi.c
ramstage-y	+= dxio.c
ramstage-y	+= fch.c
ramstage-y	+= mca.c
ramstage-y	+= ../cezanne/mca.c
ramstage-y	+= memmap.c
ramstage-y	+= mp.c
ramstage-y	+= nbio.c
ramstage-y	+= pci_windows.c
ramstage-y	+= pcie.c
ramstage-y	+= power.c
ramstage-y	+= root_complex.c

smm-y		+= ../picasso/gpio.c
smm-y		+= root_complex.c
smm-y		+= smihandler.c
smm-$(CONFIG_DEBUG_SMI) += ../picasso/uart.c

CPPFLAGS_common += -I$(src)/soc/amd/vermeer/include
CPPFLAGS_common += -I$(src)/soc/amd/vermeer/acpi
# The FCH and the pins are the same as on Picasso.
CPPFLAGS_common += -I$(src)/soc/amd/picasso/include
CPPFLAGS_common += -I$(src)/soc/amd/picasso/acpi

ifneq ($(call strip_quotes,$(CONFIG_VERMEER_VENDOR_BIOS)),)

VENDOR_FW := $(obj)/vendor_fw

# The directories for this CPU are in the last 16 MiB of a vendor image. amdfwread writes the
# chipset firmware last.
$(VENDOR_FW)/promontory19.bin: $(call strip_quotes,$(CONFIG_VERMEER_VENDOR_BIOS)) $(AMDFWREAD)
	@printf "    AMDFWREAD  $(subst $(obj)/,,$(@))\n"
	mkdir -p $(@D)
	tail -c 16777216 $< > $(@D)/bios.rom
	$(AMDFWREAD) --extract $(@D) --psp-id 0xbc0b0500 $(@D)/bios.rom

# One microcode file per stepping
define add_microcode
$(VENDOR_FW)/$(2): $(VENDOR_FW)/promontory19.bin ;
cbfs-files-y += cpu_microcode_$(1).bin
cpu_microcode_$(1).bin-file := $(VENDOR_FW)/$(2)
cpu_microcode_$(1).bin-type := microcode
cpu_microcode_$(1).bin-align := 16
endef
$(eval $(call add_microcode,a210,bios_66_0_3.bin))
$(eval $(call add_microcode,a212,bios_66_0_0.bin))

ifneq ($(call strip_quotes,$(CONFIG_AMDFW_CONFIG_FILE)),)

$(VENDOR_FW)/fw.cfg: $(call strip_quotes,$(CONFIG_AMDFW_CONFIG_FILE)) $(VENDOR_FW)/promontory19.bin
	{ echo "FIRMWARE_LOCATION $(@D)"; \
	  $(if $(CONFIG_VERMEER_SINGLE_LEVEL_AMDFW),grep -v ^PSPRCVR_FILE,cat) $<; } > $@

BIOSBIN_FILE := $(obj)/amd_biospsp.img
BIOSBIN_ELF := $(objcbfs)/bootblock_fixed_data.elf
biosbin_load = $(shell $(READELF_bootblock) -Wl $(BIOSBIN_ELF) | awk '/LOAD/ {print $$$(1)}')

$(BIOSBIN_FILE): $(BIOSBIN_ELF) $(AMDCOMPRESS)
	@printf "    AMDCOMPRS  $(subst $(obj)/,,$(@))\n"
	$(AMDCOMPRESS) --infile $< --outfile $@ \
		$(if $(CONFIG_VERMEER_SINGLE_LEVEL_AMDFW),--elfcopy,--compress) --maxsize $(call biosbin_load,5)

$(obj)/amdfw.rom: $(BIOSBIN_FILE) $(VENDOR_FW)/fw.cfg $(AMDFWTOOL) $(obj)/fmap_config.h
	@printf "    AMDFWTOOL  $(subst $(obj)/,,$(@))\n"
	$(AMDFWTOOL) $(OPT_DEBUG_AMDFWTOOL) \
		--config $(VENDOR_FW)/fw.cfg \
		--use-pspsecureos \
		$(if $(CONFIG_VERMEER_SINGLE_LEVEL_AMDFW),--single-level) \
		--soft-fuse $(CONFIG_PSP_SOFTFUSE) \
		--promontory19 $(VENDOR_FW)/promontory19.bin \
		--sub 1 --instance 0 --apcb $(VENDOR_FW)/bios_60_1_0.bin \
		--sub 1 --instance 10 --apcb $(VENDOR_FW)/bios_68_1_0.bin \
		--sub 1 --instance 18 --apcb $(VENDOR_FW)/bios_68_1_8.bin \
		--apob-base $(CONFIG_PSP_APOB_DRAM_ADDRESS) \
		--bios-bin $(BIOSBIN_FILE) \
		$(if $(CONFIG_VERMEER_SINGLE_LEVEL_AMDFW),--bios-bin-uncomp) \
		--bios-bin-dest $(call biosbin_load,3) \
		--bios-uncomp-size $(call biosbin_load,5) \
		--spi-read-mode $(CONFIG_EFS_SPI_READ_MODE) \
		--spi-speed $(CONFIG_EFS_SPI_SPEED) \
		--spi-micron-flag $(CONFIG_EFS_SPI_MICRON_FLAG) \
		--location $(CONFIG_AMD_FWM_POSITION) \
		--flashsize $(CONFIG_ROM_SIZE) \
		--output $@

endif # CONFIG_AMDFW_CONFIG_FILE
endif # CONFIG_VERMEER_VENDOR_BIOS

endif
