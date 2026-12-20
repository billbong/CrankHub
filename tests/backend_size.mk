# Run in a fresh build/<temporary> directory. Reuse standalone SDK flags
# and Lua source list. Overriding SRC also replaces the SDK's setup.c append.
override SRC = $(HUB)/tests/backend_size.c $(CORE)/arena.c $(SDK)/C_API/buildsupport/setup.c
ifeq ($(BACKEND),AI_LUA)
override SRC += $(CORE)/lua_move.c $(addprefix $(LUA_SRC)/,$(addsuffix .c,$(LUA_CORE)))
endif
include ../../standalone/Makefile
UDEFS += -DBACKEND=$(BACKEND)
