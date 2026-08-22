# feSO — Makefile unificado

# Prefer build/cross (tarball/local), then Dev Container /opt/cross
CROSS_PREFIX ?= $(shell \
	if [ -x "$(CURDIR)/build/cross/bin/i386-elf-g++" ]; then \
		printf '%s' "$(CURDIR)/build/cross/bin/i386-elf-"; \
	elif [ -x "/opt/cross/bin/i386-elf-g++" ]; then \
		printf '%s' "/opt/cross/bin/i386-elf-"; \
	else \
		printf '%s' "$(CURDIR)/build/cross/bin/i386-elf-"; \
	fi)
CXX      := $(CROSS_PREFIX)g++
LD       := $(CROSS_PREFIX)ld
NASM     := nasm -f elf

BUILD    := build
ISO      := $(BUILD)/feso.iso
ISO_ROOT := $(BUILD)/iso

CXXFLAGS := -Wall -w -O0 -fpermissive -fstrength-reduce -fomit-frame-pointer \
            -finline-functions -fno-exceptions -fno-builtin \
            -I. -Ihal -Ikernel/include -Ilib/include \
            -Iarch/x86/cpu -Iarch/x86/interrupt -Iarch/x86/boot -Ikernel/adaptadores \
            -Idrivers/Console/include -Idrivers/Fat/include -Idrivers/Iso9660/include \
            -Iapps/Editor/include -Iapps/Egauss/include

ifdef FESO_TESTES_BOOT
CXXFLAGS += -DFESO_TESTES_BOOT
endif

ifdef FESO_DEBUG_BOOT
CXXFLAGS += -DFESO_DEBUG_BOOT
endif

LIB_CPP := lib/Syscall.cpp lib/Io.cpp lib/Ide.cpp lib/Memoria.cpp lib/Util.cpp lib/Sistimer.cpp
LIB_OBJ := $(patsubst lib/%.cpp,$(BUILD)/lib/%.o,$(LIB_CPP)) $(BUILD)/lib/_Syscall.o
HAL_IO_OBJ := $(BUILD)/arch/x86/io/ports.o

ARCH_ASM    := arch/x86/boot/Start.asm
ARCH_CPP    := $(wildcard arch/x86/cpu/*.cpp) $(wildcard arch/x86/interrupt/*.cpp) \
               $(wildcard arch/x86/io/*.cpp) $(wildcard arch/x86/mm/*.cpp)
KERNEL_CPP  := $(wildcard kernel/*.cpp)
ADAPT_CPP   := $(wildcard kernel/adaptadores/*.cpp)

ARCH_OBJ    := $(BUILD)/arch/x86/boot/Start.o \
               $(patsubst arch/x86/%.cpp,$(BUILD)/arch/x86/%.o,$(ARCH_CPP))
KERNEL_OBJ  := $(patsubst kernel/%.cpp,$(BUILD)/kernel/%.o,$(KERNEL_CPP)) \
               $(patsubst kernel/adaptadores/%.cpp,$(BUILD)/kernel/adaptadores/%.o,$(ADAPT_CPP))

KERNEL_BIN  := $(BUILD)/kernel.bin
TRAMP_OUT   := $(BUILD)/trampolim.o

DRIVER_MODULES := console fat hdd ide iso9660 timer
APP_MODULES    := editor idle shell egauss strassen matrizes tetris

DRIVER_SRC_console  := drivers/Console/Console.cpp drivers/Console/Teclado.cpp drivers/Console/Video.cpp
DRIVER_SRC_fat      := drivers/Fat/Fat.cpp drivers/Fat/Fataux.cpp
DRIVER_SRC_hdd      := drivers/Hdd/Hdd.cpp
DRIVER_SRC_ide      := drivers/Ide/Ide.cpp
DRIVER_SRC_iso9660  := drivers/Iso9660/Iso9660.cpp
DRIVER_SRC_timer    := drivers/Timer/Timer.cpp

APP_SRC_editor   := apps/Editor/Editor.cpp
APP_SRC_idle     := apps/Idle/Idle.cpp
APP_SRC_shell    := apps/Shell/Shell.cpp
APP_SRC_egauss   := apps/Egauss/Egauss.cpp
APP_SRC_strassen := apps/Strassen/Strassen.cpp
APP_SRC_matrizes := apps/Matrizes/Matrizes.cpp
APP_SRC_tetris   := apps/Tetris/Tetris.cpp

DRIVER_TARGETS := $(addprefix $(BUILD)/drivers/,$(addsuffix .o,$(DRIVER_MODULES)))
APP_TARGETS    := $(addprefix $(BUILD)/apps/,$(addsuffix .o,$(APP_MODULES)))

.PHONY: all iso run run-gui run-test test test-host test-qemu prepare-grub-legacy docs clean format format-check lint lint-fix

all: $(KERNEL_BIN) $(TRAMP_OUT) $(DRIVER_TARGETS) $(APP_TARGETS)

prepare-grub-legacy:
	@bash scripts/prepare-grub-legacy.sh

iso: all prepare-grub-legacy
	@mkdir -p $(ISO_ROOT)/boot/grub $(ISO_ROOT)/drivers $(ISO_ROOT)/app
	cp $(KERNEL_BIN) $(ISO_ROOT)/boot/kernel.bin
	cp $(TRAMP_OUT) $(ISO_ROOT)/drivers/tramp.o
	@for m in $(DRIVER_MODULES); do cp $(BUILD)/drivers/$$m.o $(ISO_ROOT)/drivers/; done
	@for m in $(APP_MODULES); do cp $(BUILD)/apps/$$m.o $(ISO_ROOT)/app/; done
	cp platform/isofiles/app/doc.txt $(ISO_ROOT)/app/doc.txt
	cp platform/grub/legacy/* $(ISO_ROOT)/boot/grub/
	cp platform/grub/menu.lst $(ISO_ROOT)/boot/grub/menu.lst
	xorriso -as mkisofs -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 \
		-boot-info-table -o $(ISO) $(ISO_ROOT)

run: iso
	qemu-system-i386 -cdrom $(ISO) -m 128M -serial stdio -display none -no-reboot -no-shutdown

run-gui: iso
	qemu-system-i386 -cdrom $(ISO) -m 128M -display gtk -no-reboot -no-shutdown

# Headless boot with isa-debugcon log (port 0xE9). Rebuild with FESO_DEBUG_BOOT=1.
debug-boot: iso
	@rm -f $(BUILD)/feso-debug.log
	timeout 8 qemu-system-i386 -cdrom $(ISO) -m 128M -display none \
		-chardev file,id=debug,path=$(BUILD)/feso-debug.log \
		-device isa-debugcon,chardev=debug,iobase=0xe9 \
		-no-reboot -no-shutdown || true
	@echo "=== feso-debug.log ==="
	@cat $(BUILD)/feso-debug.log 2>/dev/null; echo
	@echo "=== legend (markers) ==="
	@echo "C=console main  V=vid init done  8=msg to port 80  n=port80 fail"
	@echo "m=console got msg  A=new client  I=IMPRIMIR  R/r=stdout open ok/fail"
	@echo "P=printed  s=shell loaded  E#=exception  X=console killed"

run-test: iso
	timeout 120 qemu-system-i386 -cdrom $(ISO) -m 128M -serial stdio \
		-display none -no-reboot | tee $(BUILD)/qemu.log; \
	grep -q TESTES_OK $(BUILD)/qemu.log

test: test-host test-qemu
test-host: $(BUILD)/test_host
	$(BUILD)/test_host
test-qemu:
	$(MAKE) iso FESO_TESTES_BOOT=1
	bash tests/qemu/run.sh $(ISO)

docs:
	doxygen Doxyfile

format:
	@bash scripts/format.sh apply

format-check:
	@bash scripts/format.sh check

lint:
	@bash scripts/lint.sh

lint-fix:
	@FIX=1 bash scripts/lint.sh

clean:
	rm -rf $(BUILD)

# Kernel
$(KERNEL_BIN): $(ARCH_OBJ) $(KERNEL_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T arch/x86/boot/link.ld -o $@ $(ARCH_OBJ) $(KERNEL_OBJ)

$(TRAMP_OUT): $(BUILD)/trampolim_raw.o
	@mkdir -p $(dir $@)
	$(LD) -T arch/x86/boot/linktramp.ld -o $@ $<

$(BUILD)/trampolim_raw.o: arch/x86/boot/trampolim.asm
	@mkdir -p $(dir $@)
	$(NASM) -o $@ $<

$(BUILD)/arch/x86/boot/Start.o: arch/x86/boot/Start.asm
	@command -v nasm >/dev/null 2>&1 || { echo "Erro: nasm nao encontrado. Instale nasm ou use o Dev Container."; exit 1; }
	@mkdir -p $(dir $@)
	$(NASM) -o $@ $<

$(BUILD)/arch/x86/%.o: arch/x86/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD)/kernel/adaptadores/%.o: kernel/adaptadores/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD)/kernel/%.o: kernel/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Lib
$(BUILD)/lib/%.o: lib/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD)/lib/_Syscall.o: lib/_Syscall.asm
	@mkdir -p $(dir $@)
	$(NASM) -o $@ $<

# Module helpers
define compile_module_objs
$(foreach src,$(1),$(BUILD)/mod/$(2)/$(notdir $(basename $(src))).o: $(src)
	@mkdir -p $$(dir $$@)
	$(CXX) $(CXXFLAGS) -c -o $$@ $$<
)
endef

$(eval $(call compile_module_objs,$(DRIVER_SRC_console),console))
$(eval $(call compile_module_objs,$(DRIVER_SRC_fat),fat))
$(eval $(call compile_module_objs,$(DRIVER_SRC_hdd),hdd))
$(eval $(call compile_module_objs,$(DRIVER_SRC_ide),ide))
$(eval $(call compile_module_objs,$(DRIVER_SRC_iso9660),iso9660))
$(eval $(call compile_module_objs,$(DRIVER_SRC_timer),timer))
$(eval $(call compile_module_objs,$(APP_SRC_editor),editor))
$(eval $(call compile_module_objs,$(APP_SRC_idle),idle))
$(eval $(call compile_module_objs,$(APP_SRC_shell),shell))
$(eval $(call compile_module_objs,$(APP_SRC_egauss),egauss))
$(eval $(call compile_module_objs,$(APP_SRC_strassen),strassen))
$(eval $(call compile_module_objs,$(APP_SRC_matrizes),matrizes))
$(eval $(call compile_module_objs,$(APP_SRC_tetris),tetris))

MOD_CONSOLE_OBJS  := $(addprefix $(BUILD)/mod/console/,$(notdir $(DRIVER_SRC_console:.cpp=.o)))
MOD_FAT_OBJS      := $(addprefix $(BUILD)/mod/fat/,$(notdir $(DRIVER_SRC_fat:.cpp=.o)))
MOD_HDD_OBJS      := $(BUILD)/mod/hdd/Hdd.o
MOD_IDE_OBJS      := $(BUILD)/mod/ide/Ide.o
MOD_ISO9660_OBJS  := $(BUILD)/mod/iso9660/Iso9660.o
MOD_TIMER_OBJS    := $(BUILD)/mod/timer/Timer.o
MOD_EDITOR_OBJS   := $(BUILD)/mod/editor/Editor.o
MOD_IDLE_OBJS     := $(BUILD)/mod/idle/Idle.o
MOD_SHELL_OBJS    := $(BUILD)/mod/shell/Shell.o
MOD_EGAUSS_OBJS   := $(BUILD)/mod/egauss/Egauss.o
MOD_STRASSEN_OBJS := $(BUILD)/mod/strassen/Strassen.o
MOD_MATRIZES_OBJS := $(BUILD)/mod/matrizes/Matrizes.o
MOD_TETRIS_OBJS   := $(BUILD)/mod/tetris/Tetris.o

$(BUILD)/drivers/console.o: $(MOD_CONSOLE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_CONSOLE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/fat.o: $(MOD_FAT_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_FAT_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/hdd.o: $(MOD_HDD_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_HDD_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/ide.o: $(MOD_IDE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_IDE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/iso9660.o: $(MOD_ISO9660_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_ISO9660_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/timer.o: $(MOD_TIMER_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_TIMER_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/apps/editor.o: $(MOD_EDITOR_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_EDITOR_OBJS) $(LIB_OBJ)

$(BUILD)/apps/idle.o: $(MOD_IDLE_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_IDLE_OBJS) $(LIB_OBJ)

$(BUILD)/apps/shell.o: $(MOD_SHELL_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_SHELL_OBJS) $(LIB_OBJ)

$(BUILD)/apps/egauss.o: $(MOD_EGAUSS_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_EGAUSS_OBJS) $(LIB_OBJ)

$(BUILD)/apps/strassen.o: $(MOD_STRASSEN_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_STRASSEN_OBJS) $(LIB_OBJ)

$(BUILD)/apps/matrizes.o: $(MOD_MATRIZES_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_MATRIZES_OBJS) $(LIB_OBJ)

$(BUILD)/apps/tetris.o: $(MOD_TETRIS_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_TETRIS_OBJS) $(LIB_OBJ)

# Host tests
$(BUILD)/test_host: tests/host/test_loader.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++17 -Wall -Wextra -Ikernel/include -o $@ tests/host/test_loader.cpp
