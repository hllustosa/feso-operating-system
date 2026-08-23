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
            -I. -Ihal -Ikernel/include \
            -Ikernel/memoria/include -Ikernel/processo/include -Ikernel/mensagem \
            -Ikernel/virtual_fs -Ikernel/syscall -Ikernel/loader -Ikernel/testes -Ikernel/util \
            -Ilib/include \
            -Iarch/x86/cpu -Iarch/x86/interrupt -Iarch/x86/boot -Ikernel/adaptadores \
            -Idrivers/console/include -Idrivers/fat/include -Idrivers/iso9660/include \
            -Idrivers/hdd/include -Idrivers/ide/include -Idrivers/timer/include

ifdef FESO_TESTES_BOOT
CXXFLAGS += -DFESO_TESTES_BOOT
endif

ifdef FESO_DEBUG_BOOT
CXXFLAGS += -DFESO_DEBUG_BOOT
endif

LIB_CPP := lib/syscall.cpp lib/io.cpp lib/ide.cpp lib/memoria.cpp lib/util.cpp lib/sistimer.cpp
LIB_ASM := arch/x86/cpu/syscall.asm
LIB_OBJ := $(patsubst lib/%.cpp,$(BUILD)/lib/%.o,$(LIB_CPP)) $(BUILD)/arch/x86/cpu/syscall.o
HAL_IO_OBJ := $(BUILD)/arch/x86/io/ports.o
HAL_CPU_OPS_OBJ := $(BUILD)/arch/x86/cpu/cpu_ops.o

ARCH_ASM    := arch/x86/boot/start.asm
ARCH_CPP    := $(wildcard arch/x86/cpu/*.cpp) $(wildcard arch/x86/interrupt/*.cpp) \
               $(wildcard arch/x86/io/*.cpp) $(wildcard arch/x86/mm/*.cpp)
KERNEL_MODS := memoria processo mensagem virtual_fs syscall loader testes util
KERNEL_CPP  := kernel/main.cpp $(foreach m,$(KERNEL_MODS),$(wildcard kernel/$(m)/*.cpp))
ADAPT_CPP   := $(wildcard kernel/adaptadores/*.cpp)

ARCH_OBJ    := $(BUILD)/arch/x86/boot/start.o \
               $(patsubst arch/x86/%.cpp,$(BUILD)/arch/x86/%.o,$(ARCH_CPP))
KERNEL_OBJ  := $(patsubst kernel/%.cpp,$(BUILD)/kernel/%.o,$(KERNEL_CPP)) \
               $(patsubst kernel/adaptadores/%.cpp,$(BUILD)/kernel/adaptadores/%.o,$(ADAPT_CPP))

KERNEL_BIN  := $(BUILD)/boot/kernel
TRAMP_OUT   := $(BUILD)/trampolim

DRIVER_MODULES := console fat hdd ide iso9660 timer
APP_MODULES    := editor idle shell egauss strassen matrizes tetris

DRIVER_SRC_console  := drivers/console/console.cpp drivers/console/teclado.cpp drivers/console/video.cpp
DRIVER_SRC_fat      := drivers/fat/fat.cpp drivers/fat/fat_aux.cpp
DRIVER_SRC_hdd      := drivers/hdd/hdd.cpp
DRIVER_SRC_ide      := drivers/ide/ide.cpp
DRIVER_SRC_iso9660  := drivers/iso9660/iso9660.cpp
DRIVER_SRC_timer    := drivers/timer/timer.cpp

APP_SRC_editor   := apps/editor/editor.cpp
APP_SRC_idle     := apps/idle/idle.cpp
APP_SRC_shell    := apps/shell/shell.cpp
APP_SRC_egauss   := apps/egauss/egauss.cpp
APP_SRC_strassen := apps/strassen/strassen.cpp
APP_SRC_matrizes := apps/matrizes/matrizes.cpp
APP_SRC_tetris   := apps/tetris/tetris.cpp

DRIVER_TARGETS := $(addprefix $(BUILD)/drivers/,$(DRIVER_MODULES))
APP_TARGETS    := $(addprefix $(BUILD)/apps/,$(APP_MODULES))

.PHONY: all iso run run-gui run-test test test-host test-qemu prepare-grub-legacy docs clean format format-check lint lint-fix compile_commands

all: $(KERNEL_BIN) $(TRAMP_OUT) $(DRIVER_TARGETS) $(APP_TARGETS)

# Banco de compilação para IntelliSense (Ctrl+Click no Cursor/VS Code)
compile_commands:
	python3 scripts/gen_compile_commands.py

compile_commands.json: scripts/gen_compile_commands.py Makefile
	python3 scripts/gen_compile_commands.py

prepare-grub-legacy:
	@bash scripts/prepare-grub-legacy.sh

iso: all prepare-grub-legacy
	@mkdir -p $(ISO_ROOT)/boot/grub $(ISO_ROOT)/drivers $(ISO_ROOT)/app
	cp $(KERNEL_BIN) $(ISO_ROOT)/boot/kernel
	cp $(TRAMP_OUT) $(ISO_ROOT)/drivers/tramp
	@for m in $(DRIVER_MODULES); do cp $(BUILD)/drivers/$$m $(ISO_ROOT)/drivers/; done
	@for m in $(APP_MODULES); do cp $(BUILD)/apps/$$m $(ISO_ROOT)/app/; done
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

$(BUILD)/arch/x86/boot/start.o: arch/x86/boot/start.asm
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

# Stubs de chamada ao sistema: assembly mora em arch/ (ver Regra 5.7)
$(BUILD)/arch/x86/cpu/syscall.o: $(LIB_ASM)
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
MOD_HDD_OBJS      := $(addprefix $(BUILD)/mod/hdd/,$(notdir $(DRIVER_SRC_hdd:.cpp=.o)))
MOD_IDE_OBJS      := $(addprefix $(BUILD)/mod/ide/,$(notdir $(DRIVER_SRC_ide:.cpp=.o)))
MOD_ISO9660_OBJS  := $(addprefix $(BUILD)/mod/iso9660/,$(notdir $(DRIVER_SRC_iso9660:.cpp=.o)))
MOD_TIMER_OBJS    := $(addprefix $(BUILD)/mod/timer/,$(notdir $(DRIVER_SRC_timer:.cpp=.o)))
MOD_EDITOR_OBJS   := $(addprefix $(BUILD)/mod/editor/,$(notdir $(APP_SRC_editor:.cpp=.o)))
MOD_IDLE_OBJS     := $(addprefix $(BUILD)/mod/idle/,$(notdir $(APP_SRC_idle:.cpp=.o)))
MOD_SHELL_OBJS    := $(addprefix $(BUILD)/mod/shell/,$(notdir $(APP_SRC_shell:.cpp=.o)))
MOD_EGAUSS_OBJS   := $(addprefix $(BUILD)/mod/egauss/,$(notdir $(APP_SRC_egauss:.cpp=.o)))
MOD_STRASSEN_OBJS := $(addprefix $(BUILD)/mod/strassen/,$(notdir $(APP_SRC_strassen:.cpp=.o)))
MOD_MATRIZES_OBJS := $(addprefix $(BUILD)/mod/matrizes/,$(notdir $(APP_SRC_matrizes:.cpp=.o)))
MOD_TETRIS_OBJS   := $(addprefix $(BUILD)/mod/tetris/,$(notdir $(APP_SRC_tetris:.cpp=.o)))

$(BUILD)/drivers/console: $(MOD_CONSOLE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_CONSOLE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/fat: $(MOD_FAT_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_FAT_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/hdd: $(MOD_HDD_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ) $(HAL_CPU_OPS_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_HDD_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ) $(HAL_CPU_OPS_OBJ)

$(BUILD)/drivers/ide: $(MOD_IDE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ) $(HAL_CPU_OPS_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_IDE_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ) $(HAL_CPU_OPS_OBJ)

$(BUILD)/drivers/iso9660: $(MOD_ISO9660_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_ISO9660_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/drivers/timer: $(MOD_TIMER_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/driver.ld -o $@ $(MOD_TIMER_OBJS) $(LIB_OBJ) $(HAL_IO_OBJ)

$(BUILD)/apps/editor: $(MOD_EDITOR_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_EDITOR_OBJS) $(LIB_OBJ)

$(BUILD)/apps/idle: $(MOD_IDLE_OBJS) $(LIB_OBJ) $(HAL_CPU_OPS_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_IDLE_OBJS) $(LIB_OBJ) $(HAL_CPU_OPS_OBJ)

$(BUILD)/apps/shell: $(MOD_SHELL_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_SHELL_OBJS) $(LIB_OBJ)

$(BUILD)/apps/egauss: $(MOD_EGAUSS_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_EGAUSS_OBJS) $(LIB_OBJ)

$(BUILD)/apps/strassen: $(MOD_STRASSEN_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_STRASSEN_OBJS) $(LIB_OBJ)

$(BUILD)/apps/matrizes: $(MOD_MATRIZES_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_MATRIZES_OBJS) $(LIB_OBJ)

$(BUILD)/apps/tetris: $(MOD_TETRIS_OBJS) $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(LD) -T platform/link/app.ld -o $@ $(MOD_TETRIS_OBJS) $(LIB_OBJ)

# Host tests
$(BUILD)/test_host: tests/host/test_loader.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++17 -Wall -Wextra -DFESO_ARCH_X86 -I. -Ikernel/include -o $@ tests/host/test_loader.cpp
