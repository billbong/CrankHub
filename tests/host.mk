# Compile the same four host suites with and without instrumentation.
HOST_BINS := build/bench build/test-tide build/test-hub build/test-feed
SAN_FLAGS := -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
BENCH_SRC := $(addprefix src/bench/,arena.c arena_vm.c world.c vm.c lua_move.c host.c) src/lua_runtime.c
MONO_FLAGS := -I$(MONO) -I$(MONO)/optional
HOST_FLAGS := $(FLAGS) -O2 $(CFLAGS)
HOST_DEPS := $(HEADERS) tests/host.mk Makefile

.PHONY: test sanitize timing-fixture check-docs
test: check-docs timing-fixture cartridges $(HOST_BINS)
	python3 scripts/feed.py
	./build/test-feed
	./build/test-hub
	./build/test-tide
	python3 tests/bench/check.py ./build/bench
	PYTHONPATH=scripts python3 tests/release/release_test.py
	PYTHONPATH=scripts python3 tests/catalog/cartridge_test.py
	PYTHONPATH=scripts python3 tests/catalog/publish.py

sanitize: timing-fixture cartridges build/sanitize build/tide-sanitize build/hub-sanitize build/feed-sanitize
	python3 tests/bench/check.py ./build/sanitize
	./build/tide-sanitize
	./build/hub-sanitize
	./build/feed-sanitize

check-docs:
	python3 tests/docs.py

timing-fixture:
	python3 scripts/cartridge.py tests/games/tempo

build/sanitize build/tide-sanitize build/hub-sanitize build/feed-sanitize: private HOST_FLAGS := $(FLAGS) $(SAN_FLAGS)

build/bench build/sanitize: $(BENCH_SRC) $(HOST_DEPS)
	@mkdir -p build
	$(CC) $(HOST_FLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -o $@

build/test-tide build/tide-sanitize: $(TIDE_SRC) tests/games/tide.c build/waves.inc $(HOST_DEPS)
	$(CC) $(HOST_FLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -lm -o $@

build/test-hub build/hub-sanitize: $(HUB_SRC) tests/games/hub.c tests/games/sprites.c tests/games/starter.h $(EMBEDDED) $(HOST_DEPS)
	$(CC) $(HOST_FLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -lm -o $@

build/test-feed build/feed-sanitize: tests/catalog/feed.c $(FEED_SRC) src/feed_pins.inc $(HOST_DEPS)
	@mkdir -p build
	$(CC) $(HOST_FLAGS) $(MONO_FLAGS) $(filter %.c,$^) -o $@

.PHONY: check-starter
check-starter: build/test-hub
	python3 scripts/cartridge.py games/starter --check
	./build/test-hub --starter build/starter-1.crank

.PHONY: check-saves
check-saves:
	PYTHONPATH=scripts python3 tests/saves/save_fixture.py

.PHONY: save-fixture
save-fixture:
	@mkdir -p build
	$(CC) -DTEST_CATALOGS -I"$(FIXTURES)" $(FLAGS) -O2 $(MONO_FLAGS) tests/saves/save.c src/save.c $(FEED_SRC) -o build/save-test
