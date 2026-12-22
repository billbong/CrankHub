# Run in a fresh build/<temporary> directory. Reuse standalone SDK flags
# and Lua source list. Overriding SRC also replaces the SDK's setup.c append.
override SRC = $(HUB)/crankbench/tests/backend_size.c $(HUB)/crankbench/src/bench/arena.c $(SDK)/C_API/buildsupport/setup.c
ifeq ($(BACKEND),AI_LUA)
override SRC += $(HUB)/crankbench/src/bench/lua_move.c $(CORE)/lua_runtime.c $(addprefix $(LUA_SRC)/,$(addsuffix .c,$(LUA_CORE)))
endif
include ../../standalone/Makefile
UDEFS += -DBACKEND=$(BACKEND)
UINCDIR += $(HUB)/crankbench/src
