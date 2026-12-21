SDK := $(PLAYDATE_SDK_PATH)
ifeq ($(wildcard $(SDK)/C_API/buildsupport/common.mk),)
$(error Set PLAYDATE_SDK_PATH to the extracted Playdate SDK)
endif
ifeq ($(wildcard $(LUA_SRC)/lua.h),)
$(error Set LUA_SRC to the absolute path of lua-5.4.8/src)
endif
HEAP_SIZE = 8388208
STACK_SIZE = 61800
PRODUCT = CrankHub.pdx
CORE := $(abspath ../src)
MONO := $(abspath ../third_party/monocypher)
UINCDIR = $(MONO) $(MONO)/optional build $(CORE) $(LUA_SRC)
ULIBS = -lm
LUA_CORE := lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject \
            lopcodes lparser lstate lstring ltable ltm lundump lvm lzio
SRC = main.c download.c save_pd.c $(CORE)/save.c $(CORE)/feed.c $(MONO)/monocypher.c $(MONO)/optional/monocypher-ed25519.c \
      $(CORE)/package.c $(CORE)/session.c $(CORE)/arcade.c $(CORE)/ink.c $(CORE)/cart.c \
      $(CORE)/tide.c $(CORE)/tide_draw.c $(CORE)/tide_waves.c $(CORE)/lua_runtime.c \
      $(addprefix $(CORE)/bench/,arena.c arena_vm.c world.c vm.c lua_move.c) \
      $(addprefix $(LUA_SRC)/,$(addsuffix .c,$(LUA_CORE)))
include $(SDK)/C_API/buildsupport/common.mk
# The benchmark uses a fixed hash seed, no wall clock, POSIX I/O or C++ unwinding.
UDEFS += '-Dluai_makeseed(L)=12345u'
LDFLAGS += --specs=nosys.specs -Wl,--defsym=__exidx_start=0,--defsym=__exidx_end=0
ifeq ($(detected_OS),Linux)
# common.mk places -lm before source files. Keep it for Lua's math symbols.
SIMCOMPILER += -Wl,--no-as-needed -Wl,-Bsymbolic-functions
endif

# Keep the screen label and CSV name synchronized with the source metadata.
RELEASE_VERSION := $(shell sed -n 's/^version=//p' Source/pdxinfo)
VERSION_FLAG := '-DCRANK_VERSION="$(RELEASE_VERSION)"'
UDEFS += $(VERSION_FLAG)
SIMCOMPILER += $(VERSION_FLAG)
build/main.o build/download.o build/pdex.$(DYLIB_EXT): Source/pdxinfo

build/waves.inc: ../games/blacktide/waves.lua ../scripts/embed-lua.py
	mkdir -p build
	python3 ../scripts/embed-lua.py $< $@
build/$(CORE)/tide_waves.o build/pdex.$(DYLIB_EXT): build/waves.inc

build/moon.inc: ../games/moonshift/main.lua ../scripts/embed-lua.py
	mkdir -p build
	python3 ../scripts/embed-lua.py $< $@ --bytes
build/$(CORE)/cart.o build/pdex.$(DYLIB_EXT): build/moon.inc
build/pdex.$(DYLIB_EXT): $(wildcard $(CORE)/*.h $(CORE)/bench/*.h) download.h $(CORE)/feed_pins.inc
build/download.o build/save_pd.o build/$(CORE)/feed.o: $(CORE)/feed.h $(CORE)/feed_pins.inc

# Render launch assets on the build host, then compile them with pdc.
build/art: ../scripts/launcher.c $(CORE)/arcade.c $(CORE)/ink.c $(wildcard $(CORE)/*.h)
	mkdir -p build
	cc -std=c11 -O2 -I$(CORE) ../scripts/launcher.c $(CORE)/arcade.c $(CORE)/ink.c -lm -o $@
.PHONY: launcher
launcher: build/art
	python3 ../scripts/launcher.py build/art Source/launcher
all: launcher
