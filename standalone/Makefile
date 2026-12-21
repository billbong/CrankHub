SDK := $(PLAYDATE_SDK_PATH)
HUB := $(abspath ../..)
CORE := $(HUB)/src
HEAP_SIZE = 8388208
STACK_SIZE = 61800
PRODUCT = Standalone.pdx
UINCDIR = build $(CORE) $(LUA_SRC) $(HUB)/build
ULIBS = -lm
LUA_CORE := lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio
SRC = main.c $(addprefix $(CORE)/,package.c session.c ink.c cart.c tide.c tide_draw.c tide_waves.c lua_runtime.c) $(addprefix $(LUA_SRC)/,$(addsuffix .c,$(LUA_CORE)))
include $(SDK)/C_API/buildsupport/common.mk
UDEFS += '-Dluai_makeseed(L)=12345u'
LDFLAGS += --specs=nosys.specs -Wl,--defsym=__exidx_start=0,--defsym=__exidx_end=0
SIMCOMPILER += -Wl,--no-as-needed -Wl,-Bsymbolic-functions
ifeq ($(DIRECT_BLACKTIDE),1)
UDEFS += -DDIRECT_BLACKTIDE
SIMCOMPILER += -DDIRECT_BLACKTIDE
else
build/main.o build/pdex.so: build/payload.inc
endif
