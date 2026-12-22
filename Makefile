# stonebreak.dev — Pure ISO C11 (Ignite UI Native Vulkan + Freestanding WASM)

IGNITE_UI_DIR ?= ../ignite-ui
IGNI          := $(IGNITE_UI_DIR)/bin/igni
EMBED_STR     := $(IGNITE_UI_DIR)/bin/iui-embed-str

CC            ?= gcc
CLANG         ?= clang
GLSLC         ?= glslc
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

IGNITE_INC    := -I$(IGNITE_UI_DIR)/include -I$(IGNITE_UI_DIR)/include/igniteui/core -I$(BUILD_DIR)
CORE_LIB      := $(IGNITE_UI_DIR)/build/libigniteui_core.a
NATIVE_LIB    := $(IGNITE_UI_DIR)/build/libigniteui_native.a

NATIVE_CFLAGS := $(STRICT_C11) $(OPT) -fPIC $(IGNITE_INC) $(WL_CFLAGS)

WASM_CFLAGS   := --target=wasm32 -std=c11 -Oz -ffunction-sections -fdata-sections -flto \
                 -fmerge-all-constants -nostdlib -fno-builtin -ffreestanding \
                 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes \
                 -I$(IGNITE_UI_DIR)/src/backends/wasm/wasm_libc $(IGNITE_INC)
WASM_LDFLAGS  := --no-entry --allow-undefined --gc-sections --strip-all \
                 --compress-relocations --merge-data-segments -O2 --lto-O2
WASM_OPT_FLAGS := -Oz --enable-bulk-memory --enable-sign-ext --enable-nontrapping-float-to-int \
                  --enable-mutable-globals --enable-multivalue --enable-reference-types

WASM_OBJS     := $(IGNITE_UI_DIR)/build/wasm/wasm_libc.o \
                 $(IGNITE_UI_DIR)/build/wasm/wasm_core_unity.o \
                 $(IGNITE_UI_DIR)/build/wasm/wasm_backend.o

APP_BIN       := $(BIN_DIR)/stonebreak-dev
MOD_SO        := $(BUILD_DIR)/stonebreak_mod.so
WASM_OUT      := $(SITE_DIR)/stonebreak.wasm

SPV_HDR       := $(SHADER_OUT)/stonebreak_hero.frag.spv.h
SRC_HDR       := $(SHADER_OUT)/stonebreak_hero_src.h
WEB_HDR       := $(SHADER_OUT)/stonebreak_hero_web.h

SHADERS_SRC   := shaders/stonebreak_hero.frag shaders/stonebreak_hero.wgsl shaders/stonebreak_hero_webgl2.frag
C_HDRS        := src/stonebreak_shader.h src/stonebreak_scene.h src/stonebreak_compiler.h

.PHONY: all native mod wasm site lint verify audit verify-parity check clean workbench

all: native mod wasm

$(BUILD_DIR) $(BIN_DIR) $(SHADER_OUT) $(SITE_DIR):
	@mkdir -p $@

$(SPV_HDR): shaders/stonebreak_hero.frag | $(SHADER_OUT)
	$(GLSLC) -Os -mfmt=c $< -o $@

$(SRC_HDR): shaders/stonebreak_hero.frag | $(SHADER_OUT)
	$(EMBED_STR) $@ k_stonebreak_hero_glsl450 shaders/stonebreak_hero.frag

$(WEB_HDR): shaders/stonebreak_hero.wgsl shaders/stonebreak_hero_webgl2.frag | $(SHADER_OUT)
	$(EMBED_STR) $@ k_stonebreak_hero_wgsl shaders/stonebreak_hero.wgsl k_stonebreak_hero_webgl2 shaders/stonebreak_hero_webgl2.frag

native: $(APP_BIN)

$(APP_BIN): src/main.c $(C_HDRS) $(SPV_HDR) $(SRC_HDR) $(CORE_LIB) $(NATIVE_LIB) | $(BIN_DIR)
	$(CC) $(NATIVE_CFLAGS) src/main.c $(NATIVE_LIB) $(CORE_LIB) -o $@ $(WL_LIBS)

mod: $(MOD_SO)

$(MOD_SO): src/stonebreak_mod.c $(C_HDRS) $(SPV_HDR) $(SRC_HDR) | $(BUILD_DIR)
	$(CC) $(STRICT_C11) $(OPT) -fPIC -shared $(IGNITE_INC) src/stonebreak_mod.c -o $@ -lm

wasm: $(WASM_OUT) site-assets

$(WASM_OUT): src/main.c $(C_HDRS) $(WEB_HDR) $(WASM_OBJS) | $(BUILD_DIR) $(SITE_DIR)
	@test -n "$(WASM_LD)" || { echo "ERROR: wasm-ld / rust-lld not found"; exit 1; }
	$(CLANG) $(WASM_CFLAGS) -c src/main.c -o $(BUILD_DIR)/stonebreak_wasm.o
	$(WASM_LD) $(WASM_LDFLAGS) \
		-z stack-size=1048576 --initial-memory=25165824 --max-memory=67108864 \
		$(WASM_OBJS) $(BUILD_DIR)/stonebreak_wasm.o -o $@
	@if command -v wasm-opt >/dev/null 2>&1; then wasm-opt $(WASM_OPT_FLAGS) "$@" -o "$@.opt" && mv "$@.opt" "$@"; fi
	@ls -lh $@

site-assets: | $(SITE_DIR)
	@mkdir -p $(SITE_DIR)/shaders/webgpu $(SITE_DIR)/shaders/webgl2
	@cp -f $(IGNITE_UI_DIR)/site/ignite_host.js $(SITE_DIR)/ignite_host.js
	@cp -f $(IGNITE_UI_DIR)/shaders/webgpu/*.wgsl $(SITE_DIR)/shaders/webgpu/
	@cp -f $(IGNITE_UI_DIR)/shaders/webgl2/*.vert $(IGNITE_UI_DIR)/shaders/webgl2/*.frag $(SITE_DIR)/shaders/webgl2/
	@touch $(SITE_DIR)/.nojekyll

lint:
	$(IGNI) lint --json src/main.c src/stonebreak_scene.h src/stonebreak_shader.h src/stonebreak_compiler.h src/stonebreak_mod.c

verify: native
	$(IGNI) verify --json --bin ./$(APP_BIN) --view "default:" \
		--viewports 390x844,760x620,1280x720,1920x1080 \
		--dpi 1.0,1.25,1.5 --fonts 12,16,20 --themes dark

audit: native
	$(IGNI) audit --bin ./$(APP_BIN) --size 1280x720 --explore --json --screenshots-dir /tmp/stonebreak_audit

verify-parity: native wasm
	$(IGNI) verify --bin ./$(APP_BIN) --wasm $(SITE_DIR) \
		--settled-hash "#settled" \
		--viewports 1280x720,2048x1152,390x844 --dpi 1.0,1.25,2.0

workbench: mod
	$(IGNI) workbench --module $(MOD_SO) --watch src --watch shaders --build-cmd "make mod" --size 1280x760 --live

check: lint verify audit

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) $(SITE_DIR)/stonebreak.wasm $(SITE_DIR)/ignite_host.js $(SITE_DIR)/shaders
