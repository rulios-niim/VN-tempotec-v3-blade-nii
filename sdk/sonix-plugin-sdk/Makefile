# Top-level Makefile for V3 Blade Nii External microSD Plugin SDK
#
# Builds all example plugins and stages them under dist/Plugins/<id>/
# ready to copy directly onto your TempoTec V3 Blaze microSD card.
#
# Usage:
#   make target    # Build MIPS32r2 plugins for TempoTec V3 Blaze
#   make host      # Build native plugins for Linux emulator testing
#   make clean     # Clean build artifacts

EXAMPLES := hello-plugin lunar-calendar photo-gallery
DIST_DIR := dist/Plugins

.PHONY: all target host clean

all: target

target:
	@mkdir -p $(DIST_DIR)
	@for dir in $(EXAMPLES); do \
		echo "==> Building $$dir (MIPS32r2)..."; \
		$(MAKE) -C examples/$$dir target || exit 1; \
		id=$$(sed -n 's/^id[[:space:]]*=[[:space:]]*//p' examples/$$dir/plugin.ini | head -1); \
		mkdir -p $(DIST_DIR)/$$id; \
		cp examples/$$dir/plugin.ini examples/$$dir/plugin.so $(DIST_DIR)/$$id/; \
		sed -i '/^sha256[[:space:]]*=/d' $(DIST_DIR)/$$id/plugin.ini; \
		sum=$$(sha256sum $(DIST_DIR)/$$id/plugin.so | awk '{print $$1}'); \
		printf 'sha256 = %s\n' "$$sum" >> $(DIST_DIR)/$$id/plugin.ini; \
	done
	@echo "==> Done! Copy contents of $(DIST_DIR)/ to <microSD>/Plugins/"

host:
	@mkdir -p $(DIST_DIR)
	@for dir in $(EXAMPLES); do \
		echo "==> Building $$dir (host)..."; \
		$(MAKE) -C examples/$$dir host || exit 1; \
		id=$$(sed -n 's/^id[[:space:]]*=[[:space:]]*//p' examples/$$dir/plugin.ini | head -1); \
		mkdir -p $(DIST_DIR)/$$id; \
		cp examples/$$dir/plugin.ini examples/$$dir/plugin.so $(DIST_DIR)/$$id/; \
		sed -i '/^sha256[[:space:]]*=/d' $(DIST_DIR)/$$id/plugin.ini; \
		sum=$$(sha256sum $(DIST_DIR)/$$id/plugin.so | awk '{print $$1}'); \
		printf 'sha256 = %s\n' "$$sum" >> $(DIST_DIR)/$$id/plugin.ini; \
	done
	@echo "==> Done! Staged under $(DIST_DIR)/"

clean:
	@for dir in $(EXAMPLES); do \
		$(MAKE) -C examples/$$dir clean; \
	done
	rm -rf dist
