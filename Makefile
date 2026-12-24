# Beetle Adventure Racing (US) matching decompilation
#
# The ROM is built in two halves:
#   1. splat/ld: header, IPL3 and the boot segment (ROM 0x0-0x237D0, VRAM 0x80000400)
#   2. tools/modu.py: each of the 133 relocatable code modules (asm/modules/<obj>.s, later C)
#      is assembled/compiled into an ELF object and packed into its FORM MODU container
# tools/rom.py mkrom then appends the file table, the modules and the data region.

BASENAME  = beetle
VERSION  := us
BUILD_DIR = build
BASEROM   = beetle.z64

CROSS    := mips-linux-gnu-
AS        = $(CROSS)as
LD        = $(CROSS)ld
NM        = $(CROSS)nm
OBJCOPY   = $(CROSS)objcopy
PYTHON    = python3
SPLAT     = .venv/bin/splat

IDO_CC   := $(shell $(PYTHON) tools/setup_ido.py --cc-path)
CC        = $(IDO_CC)

.DEFAULT_GOAL := default

# GNU make 4 or newer (Homebrew: gmake). Apple's make 3.81 spins at full CPU on this Makefile's
# generated rules.
ifeq ($(firstword $(subst ., ,$(MAKE_VERSION))),3)
$(error GNU make 4 or newer is required; Apple's make 3.81 hangs on this Makefile. Use gmake)
endif


ASFLAGS      = -EB -mtune=vr4300 -march=vr4300 -mabi=32 -I include
MODASFLAGS   = -EB -march=vr4300 -mabi=32 -G0 -mno-pdr -I include

# Game and engine code: IDO 5.3 -O2 -g0 -mips2 (Pilotwings 64's flags; measured byte-exact)
OPT_FLAGS = -O2
GFLAG     = -g0
MIPSISET  = -mips2 -32
DEFINES   = -D_LANGUAGE_C -D_FINALROM -DF3DEX_GBI_2 -DNDEBUG
INCLUDE_CFLAGS = -I include -I tools/ultralib/include -I tools/ultralib/include/PR
CFLAGS  = -Wab,-r4300_mul -non_shared -G 0 -Xcpluscomm -fullwarn -nostdinc $(GFLAG)
CFLAGS += -woff 624,649,838,712,516,513,596,564,594,709,807,835
CFLAGS += $(DEFINES) $(INCLUDE_CFLAGS)
ASM_PROC = $(PYTHON) tools/asm-processor/build.py

TARGET    = $(BUILD_DIR)/$(BASENAME).$(VERSION)
LD_SCRIPT = $(BASENAME).ld
LD_FLAGS  = -T $(LD_SCRIPT) -T hardware_regs.ld -T undefined_syms.txt -T undefined_syms_auto.txt -T undefined_funcs_auto.txt
LD_FLAGS += -Map $(TARGET).map --no-check-sections

### boot segment (splat)

BOOT_S_FILES := $(shell find asm/boot -name '*.s' -not -path 'asm/boot/nonmatchings/*' 2>/dev/null)
BOOT_C_FILES := $(shell find src/libultra src/kernel -name '*.c' 2>/dev/null)
BOOT_O_FILES := $(foreach f,$(BOOT_S_FILES),$(BUILD_DIR)/$(f:.s=.o)) $(BUILD_DIR)/assets/ipl3.o
BOOT_O_FILES += $(foreach f,$(BOOT_C_FILES),$(BUILD_DIR)/$(f:.c=.o))

### libultra (boot segment): IDO 5.3 with ultralib's own per-directory flags, no asm-processor.
# Sources are ultralib (commit in tools/ultralib/PROVENANCE.md) built at 2.0I, except UL_REV_J:
# objects the retail library carries at a 2.0J-era revision, built with ultralib's 2.0J rules
# (-O2 outside os/). Every object was placed by whole-object match against the ROM.
UL_REV     = I
UL_OPT     = -O1
UL_MIPS    = -mips2 -o32
UL_POST    = true
UL_CFLAGS  = -c -Wab,-r4300_mul -G 0 -nostdinc -Xcpluscomm -fullwarn -woff 516,649,838,712 -non_shared
UL_DEFINES = -D_MIPS_SZLONG=32 -DF3DEX_GBI_2 -D_FINALROM -DNDEBUG
UL_INCLUDE = -I tools/ultralib/include -I tools/ultralib/include/compiler/ido -I tools/ultralib/include/PR
$(foreach d,libc sched gu mgu sp audio rg gt,$(eval $(BUILD_DIR)/src/libultra/$(d)/%.o: UL_OPT := -O3))
# The first twelve compile unchanged from ultralib at VERSION_J (io/vitbl is data only). The rest
# are the retail library's own revision of the file, between ultralib's 2.0I and 2.0J sources;
# each source opens with a note on how it differs from ultralib.
UL_REV_J :=io/vimgr io/viswapcontext io/sirawdma io/contreaddata io/motor io/pfsallocatefile \
            io/pfsdeletefile io/pfsfreeblocks io/pfsrepairid io/crc io/pfsselectbank io/vitbl \
            io/pimgr io/leointerrupt io/leodiskinit io/pfsfilestate io/pfssearchfile io/pfsinitpak \
            io/pfsnumfiles io/pfsreadwritefile io/contramread io/contpfs io/contramwrite \
            io/pfsgetstatus io/pfschecker
$(foreach f,$(UL_REV_J),$(eval $(BUILD_DIR)/src/libultra/$(f).o: UL_REV := J))
$(foreach f,$(UL_REV_J),$(eval $(BUILD_DIR)/src/libultra/$(f).o: UL_OPT := -O2))
# ll.c is 64-bit support code built -mips3; GNU ld refuses an ARCH_3 object in a 32-bit link, so
# the ELF header's architecture field is patched to MIPS II afterwards (instruction words untouched)
$(BUILD_DIR)/src/libultra/libc/ll.o: UL_MIPS := -mips3 -32
$(BUILD_DIR)/src/libultra/libc/ll.o: UL_OPT := -O1
$(BUILD_DIR)/src/libultra/libc/ll.o: UL_POST = $(PYTHON) -c "import struct,sys;p=sys.argv[1];d=bytearray(open(p,'rb').read());d[0x24:0x28]=struct.pack('>I',(struct.unpack('>I',d[0x24:0x28])[0]&0x0FFFFFFF)|0x10000000);open(p,'wb').write(d)" $@

### code modules

MODULE_NAMES := $(shell $(PYTHON) -c "import json;print(' '.join(m['name'] for m in json.load(open('modules.json'))))")
MODULE_FILES := $(foreach n,$(MODULE_NAMES),$(BUILD_DIR)/modules/$(n).mod)
# a module with src/modules/<obj>.c is built from C; without it, from asm/modules/<obj>.s
MODULE_C_FILES   := $(wildcard src/modules/*.c)
# C files with no GLOBAL_ASM left: their relocation order must match on its own
MODULE_C_COMPLETE := $(if $(MODULE_C_FILES),$(shell grep -L GLOBAL_ASM $(MODULE_C_FILES)),)
module_obj = $(if $(filter src/modules/$(1).c,$(MODULE_C_FILES)),$(BUILD_DIR)/src/modules/$(1).o,$(BUILD_DIR)/modules/$(1).o)
module_order = $(if $(filter src/modules/$(1).c,$(MODULE_C_COMPLETE)),,--order-ref $(BASEROM))

### targets

default: verify

verify: $(TARGET).z64
	@$(PYTHON) tools/rom.py verify

tools: setup-ido

# first-time setup: IDO 5.3, the boot segment's binary assets (splat) and the ROM's file table and data
setup: setup-ido
	$(SPLAT) split $(BASENAME).yaml
	@$(PYTHON) tools/rom.py extract

setup-ido:
	@$(PYTHON) tools/setup_ido.py

assets/uvft.bin assets/data.bin:
	@$(PYTHON) tools/rom.py extract

# Regenerates asm/ with splat and tools/modasm.py; not part of the build.
resplit:
	$(SPLAT) split $(BASENAME).yaml
	.venv/bin/python tools/modasm.py $(BASEROM) asm/modules

clean:
	@[ -e $(BUILD_DIR) ] && find $(BUILD_DIR)/ -mindepth 1 -delete; true

distclean: clean
	rm -rf assets

$(BUILD_DIR)/asm/%.o: asm/%.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/assets/%.o: assets/%.bin
	@mkdir -p $(dir $@)
	$(OBJCOPY) -I binary -O elf32-tradbigmips -B mips --rename-section .data=.data $< $@

$(TARGET).elf: $(BOOT_O_FILES) $(LD_SCRIPT)
	$(LD) $(LD_FLAGS) -o $@

$(TARGET).boot.bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

# every symbol the boot link defines, for resolving module references into the boot segment
$(BUILD_DIR)/boot_syms.txt: $(TARGET).elf
	$(NM) $< | awk '$$2 ~ /^[TtDdBbAaRr]$$/ { print $$3 " = 0x" $$1 ";" }' > $@

$(BUILD_DIR)/modules/%.o: asm/modules/%.s
	@mkdir -p $(dir $@)
	$(AS) $(MODASFLAGS) -o $@ $<

# must precede the generic src/%.o rule: make 3.81 takes the first matching pattern rule
$(BUILD_DIR)/src/libultra/%.o: src/libultra/%.c | setup-ido
	@mkdir -p $(dir $@)
	$(CC) $(UL_CFLAGS) $(UL_MIPS) $(UL_DEFINES) -DBUILD_VERSION=VERSION_$(UL_REV) '-DBUILD_VERSION_STRING="2.0$(UL_REV)"' $(UL_OPT) -I $(dir $<) $(UL_INCLUDE) -o $@ $<
	@$(UL_POST)
# a kernel object is rebuilt when one of its GLOBAL_ASM files changes
KERNEL_C_FILES := $(wildcard src/kernel/*.c)
$(foreach f,$(KERNEL_C_FILES),$(eval $(BUILD_DIR)/$(f:.c=.o): $(wildcard asm/boot/nonmatchings/$(basename $(f:src/%=%))/*.s)))


$(BUILD_DIR)/src/%.o: src/%.c | setup-ido
	@mkdir -p $(dir $@)
	$(ASM_PROC) $(OPT_FLAGS) $(CC) -- $(AS) $(MODASFLAGS) -- -c $(CFLAGS) $(OPT_FLAGS) $(MIPSISET) -o $@ $<

# relocation order: borrowed from the reference ROM while a module still contains assembly
define MODULE_RULE
$(BUILD_DIR)/modules/$(1).mod: $(call module_obj,$(1)) $(BUILD_DIR)/boot_syms.txt modules.json
	@mkdir -p $$(dir $$@)
	$(PYTHON) tools/modu.py pack $$< $$@ --meta modules.json --name $(1) --syms $(BUILD_DIR)/boot_syms.txt $(call module_order,$(1))
endef
$(foreach n,$(MODULE_NAMES),$(eval $(call MODULE_RULE,$(n))))

$(TARGET).z64: $(TARGET).boot.bin $(MODULE_FILES) assets/uvft.bin assets/data.bin
	$(PYTHON) tools/rom.py mkrom --boot $< --moddir $(BUILD_DIR)/modules --meta modules.json -o $@

.PHONY: default verify tools setup setup-ido resplit clean distclean progress
# No .SECONDARY: here. It made every object an intermediate, so a missing module object was
# never rebuilt while an older .mod existed.

progress:
	@.venv/bin/python tools/progress.py
