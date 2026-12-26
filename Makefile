# stonebreak.dev — Pure ISO C11 (Igni Native Vulkan + Freestanding WASM)

IGNI_DIR      ?= ../igni
IGNI          ?= $(IGNI_DIR)/bin/igni

CC            ?= gcc
CLANG         ?= clang
PKG_CONF      ?= pkg-config
WASM_LD       ?= $(shell command -v wasm-ld || { S=$$(rustc --print sysroot 2>/dev/null); [ -x "$$S/lib/rustlib/x86_64-unknown-linux-gnu/bin/rust-lld" ] && echo "$$S/lib/rustlib/x86_64-unknown-linux-gnu/bin/rust-lld -flavor wasm"; })

BUILD_DIR     := build
BIN_DIR       := bin
SHADER_OUT    := $(BUILD_DIR)/shaders
SITE_DIR      := site

STRICT_C11    := -std=c11 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes
OPT           ?= -O2 -g

WL_PKGS       := wayland-client xkbcommon vulkan freetype2 harfbuzz fontconfig libpng
WL_CFLAGS     := $(shell $(PKG_CONF) --cflags $(WL_PKGS) 2>/dev/null)
WL_LIBS       := $(shell $(PKG_CONF) --libs $(WL_PKGS) 2>/dev/null) -lm

IGNI_INC      := -I$(IGNI_DIR)/include -I$(IGNI_DIR)/include/igni/core -I$(BUILD_DIR)
CORE_LIB      := $(IGNI_DIR)/build/libigni_core.a
NATIVE_LIB    := $(IGNI_DIR)/build/libigni_native.a

NATIVE_CFLAGS := $(STRICT_C11) $(OPT) -fPIC $(IGNI_INC) $(WL_CFLAGS)

WASM_CFLAGS   := --target=wasm32 -std=c11 -Oz -ffunction-sections -fdata-sections -flto \
                 -fmerge-all-constants -nostdlib -fno-builtin -ffreestanding \
                 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes \
                 -I$(IGNI_DIR)/src/backends/wasm/wasm_libc $(IGNI_INC)
WASM_LDFLAGS  := --no-entry --allow-undefined --gc-sections --strip-all \
                 --compress-relocations --merge-data-segments -O2 --lto-O2
WASM_OPT_FLAGS := -Oz --enable-bulk-memory --enable-sign-ext --enable-nontrapping-float-to-int \
                  --enable-mutable-globals --enable-multivalue --enable-reference-types

WASM_OBJS     := $(IGNI_DIR)/build/wasm/wasm_libc.o \
                 $(IGNI_DIR)/build/wasm/wasm_core_unity.o \
                 $(IGNI_DIR)/build/wasm/wasm_backend.o
WASM_LIBS     := $(wildcard $(IGNI_DIR)/build/wasm/libigni_wasm_os.a \
                            $(IGNI_DIR)/build/wasm/libigni_wasm_pic.a)
WASM_HOST_JS  := igni_host.js igni_webgpu.js igni_webgl2.js igni_web_os.js

APP_BIN       := $(BIN_DIR)/stonebreak-dev
MOD_SO        := $(BUILD_DIR)/stonebreak_mod.so
WASM_OUT      := $(SITE_DIR)/stonebreak.wasm

HERO_HDR      := $(SHADER_OUT)/stonebreak_hero.h

SHADERS_SRC   := shaders/stonebreak_hero.frag
C_HDRS        := src/stonebreak_shader.h src/stonebreak_scene.h

.PHONY: all native mod wasm site-assets lint verify audit doctor verify-parity check clean workbench

all: native mod wasm

$(BUILD_DIR) $(BIN_DIR) $(SHADER_OUT) $(SITE_DIR):
	@mkdir -p $@

$(HERO_HDR): shaders/stonebreak_hero.frag | $(SHADER_OUT)
	$(IGNI) shader compile $< --out $@ --prefix stonebreak_hero --wasm-from-glsl

native: $(APP_BIN)

$(APP_BIN): src/main.c $(C_HDRS) $(HERO_HDR) $(CORE_LIB) $(NATIVE_LIB) | $(BIN_DIR)
	$(CC) $(NATIVE_CFLAGS) src/main.c $(NATIVE_LIB) $(CORE_LIB) -o $@ $(WL_LIBS)

mod: $(MOD_SO)

$(MOD_SO): src/stonebreak_mod.c $(C_HDRS) $(HERO_HDR) | $(BUILD_DIR)
	$(CC) $(STRICT_C11) $(OPT) -fPIC -shared $(IGNI_INC) src/stonebreak_mod.c -o $@ -lm

wasm: $(WASM_OUT) site-assets

$(WASM_OUT): src/main.c $(C_HDRS) $(HERO_HDR) $(WASM_OBJS) $(WASM_LIBS) | $(BUILD_DIR) $(SITE_DIR)
	@test -n "$(WASM_LD)" || { echo "ERROR: wasm-ld / rust-lld not found"; exit 1; }
	$(CLANG) $(WASM_CFLAGS) -c src/main.c -o $(BUILD_DIR)/stonebreak_wasm.o
	$(WASM_LD) $(WASM_LDFLAGS) \
		-z stack-size=1048576 --initial-memory=25165824 --max-memory=67108864 \
		$(WASM_OBJS) $(BUILD_DIR)/stonebreak_wasm.o $(WASM_LIBS) -o $@
	@if command -v wasm-opt >/dev/null 2>&1; then wasm-opt $(WASM_OPT_FLAGS) "$@" -o "$@.opt" && mv "$@.opt" "$@"; fi
	@ls -lh $@

site-assets: | $(SITE_DIR)
	@mkdir -p $(SITE_DIR)/shaders/webgpu $(SITE_DIR)/shaders/webgl2
	@cp -f $(IGNI_DIR)/site/igni_host.js $(SITE_DIR)/igni_host.js
	@for js in igni_webgpu.js igni_webgl2.js igni_web_os.js; do \
		if [ -f "$(IGNI_DIR)/site/$$js" ]; then cp -f "$(IGNI_DIR)/site/$$js" "$(SITE_DIR)/$$js"; fi; \
	done
	@cp -f $(IGNI_DIR)/shaders/webgpu/*.wgsl $(SITE_DIR)/shaders/webgpu/
	@cp -f $(IGNI_DIR)/shaders/webgl2/*.vert $(IGNI_DIR)/shaders/webgl2/*.frag $(SITE_DIR)/shaders/webgl2/
	@touch $(SITE_DIR)/.nojekyll

lint:
	$(IGNI) lint --strict-hygiene --json src/main.c src/stonebreak_scene.h src/stonebreak_shader.h src/stonebreak_mod.c
	$(IGNI) shader check --json $(SHADERS_SRC)

verify: native
	$(IGNI) verify --json --stress-text --bin ./$(APP_BIN) --view "settled:#settled" \
		--viewports 390x844,760x620,1280x720,1920x1080 \
		--dpi 1.0,1.25,1.5 --fonts 12,16,20 --themes dark,light

audit: native
	$(IGNI) audit --bin ./$(APP_BIN) --routes "#settled" --size 1280x720 --explore --json --screenshots-dir /tmp/stonebreak_audit

doctor: wasm
	$(IGNI) doctor --wasm $(SITE_DIR) --skip-native-deps --json

verify-parity: native wasm
	$(IGNI) verify --bin ./$(APP_BIN) --wasm $(SITE_DIR) \
		--settled-hash "#settled" \
		--viewports 1280x720,2048x1152,390x844 --dpi 1.0,1.25,2.0

workbench: mod
	$(IGNI) workbench --module $(MOD_SO) --watch src --watch shaders --build-cmd "make mod" --size 1280x760 --live

check: lint native wasm verify audit doctor
	$(IGNI) check ./$(APP_BIN) --routes "#settled" --stress-text --screenshots-dir /tmp/stonebreak_chk --json

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) $(SITE_DIR)/stonebreak.wasm $(addprefix $(SITE_DIR)/,$(WASM_HOST_JS)) $(SITE_DIR)/shaders
