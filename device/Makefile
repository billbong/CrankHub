SDK := $(PLAYDATE_SDK_PATH)
ifeq ($(wildcard $(SDK)/C_API/buildsupport/common.mk),)
$(error Set PLAYDATE_SDK_PATH to the extracted Playdate SDK)
endif
ifeq ($(wildcard $(LUA_SRC)/lua.h),)
$(error Set LUA_SRC to the absolute path of lua-5.4.8/src)
endif
HEAP_SIZE = 8388208
STACK_SIZE = 61800
PRODUCT = CrankBench.pdx
CORE := $(abspath ../src)
UINCDIR = build $(CORE) $(LUA_SRC)
ULIBS = -lm
LUA_CORE := lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject \
            lopcodes lparser lstate lstring ltable ltm lundump lvm lzio
SRC = main.c $(CORE)/tide.c $(CORE)/tide_draw.c $(CORE)/arena.c $(CORE)/arena_vm.c $(CORE)/world.c $(CORE)/vm.c $(CORE)/lua_move.c \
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
build/main.o build/pdex.$(DYLIB_EXT): Source/pdxinfo

build/waves.inc: ../games/blacktide/waves.lua ../scripts/embed-lua.py
	mkdir -p build
	python3 ../scripts/embed-lua.py $< $@
build/$(CORE)/lua_move.o build/pdex.$(DYLIB_EXT): build/waves.inc
