# Makefile for V3 Blade Nii External microSD Plugin
#
# Usage:
#   make target                  # Build MIPS32r2 plugin.so for TempoTec V3 Blaze
#   make host                    # Build native plugin.so for Linux x86_64/arm64 emulator
#   make target USE_LVGL=1       # Build with LVGL 9.6.0 UI headers enabled
#   make clean

SDK_INC := ../../include
LVGL_DIR := ../../../../sonix-player/lvgl
USE_LVGL ?= 0

CROSS_CC ?= ../../../../sonix-player/rockbox-toolchain/bin/mipsel-rockbox-linux-gnu-gcc
HOST_CC ?= gcc

COMMON_FLAGS := -O2 -Wall -fPIC -shared -I$(SDK_INC) -DUSE_LVGL=$(USE_LVGL)
ifeq ($(USE_LVGL),1)
COMMON_FLAGS += -I$(LVGL_DIR) -I../../../../sonix-player -DLV_CONF_INCLUDE_SIMPLE=1
endif

TARGET_FLAGS := -march=mips32r2 -mno-madd4 -D_FILE_OFFSET_BITS=64

.PHONY: all target host clean

all: target

target:
	$(CROSS_CC) $(COMMON_FLAGS) $(TARGET_FLAGS) hello_plugin.c -o plugin.so

host:
	$(HOST_CC) $(COMMON_FLAGS) hello_plugin.c -o plugin.so

clean:
	rm -f plugin.so
