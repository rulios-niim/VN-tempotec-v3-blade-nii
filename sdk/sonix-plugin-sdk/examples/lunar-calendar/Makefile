# Makefile for Vietnamese Lunar Calendar external microSD plugin
SDK_INC := ../../include
LVGL_DIR := ../../../../sonix-player/lvgl

CROSS_CC ?= ../../../../sonix-player/rockbox-toolchain/bin/mipsel-rockbox-linux-gnu-gcc
HOST_CC ?= gcc

COMMON_FLAGS := -O2 -Wall -fPIC -shared -I$(SDK_INC) -I$(LVGL_DIR) -I../../../../sonix-player -DLV_CONF_INCLUDE_SIMPLE=1
TARGET_FLAGS := -march=mips32r2 -mno-madd4 -D_FILE_OFFSET_BITS=64

.PHONY: all target host clean

all: target

target:
	$(CROSS_CC) $(COMMON_FLAGS) $(TARGET_FLAGS) lunar_calendar.c -lm -o plugin.so

host:
	$(HOST_CC) $(COMMON_FLAGS) lunar_calendar.c -lm -o plugin.so

clean:
	rm -f plugin.so
