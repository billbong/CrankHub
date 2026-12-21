CC ?= cc
LUA_CFLAGS ?= $(shell pkg-config --cflags lua5.4)
LUA_LIBS ?= $(shell pkg-config --libs lua5.4)
FLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -Isrc -Ibuild
SRC := src/arena.c src/arena_vm.c src/world.c src/vm.c src/lua_move.c src/host.c
HEADERS := build/waves.inc $(wildcard src/*.h)
.PHONY: test bench sanitize clean device
build/bench: $(SRC) $(HEADERS) Makefile
	@mkdir -p build
	@$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(SRC) $(LUA_LIBS) -o $@
test: timing-fixture cartridges build/test-feed build/bench build/test-tide build/test-hub
	python3 scripts/feed.py
	./build/test-feed
	./build/test-hub
	./build/test-tide
	python3 tests/check.py ./build/bench
	PYTHONPATH=scripts python3 tests/release_test.py
	PYTHONPATH=scripts python3 tests/cartridge_test.py
bench: build/bench
	@./build/bench
sanitize: timing-fixture cartridges build/waves.inc build/moon.inc
	@mkdir -p build
	$(CC) $(FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer $(LUA_CFLAGS) $(SRC) $(LUA_LIBS) -o build/sanitize
	python3 tests/check.py ./build/sanitize
	$(CC) $(FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer $(LUA_CFLAGS) $(TIDE_SRC) tests/tide.c $(LUA_LIBS) -lm -o build/tide-sanitize
	./build/tide-sanitize
	$(CC) $(FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer $(LUA_CFLAGS) $(HUB_SRC) $(LUA_LIBS) -lm -o build/hub-sanitize
	./build/hub-sanitize
	$(CC) $(FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -I$(MONO) -I$(MONO)/optional tests/feed.c $(FEED_SRC) -o build/feed-sanitize
	./build/feed-sanitize
device:
	$(MAKE) -C device all
clean:
	rm -rf build
.PHONY: smoke module-runner
module-runner:
	@mkdir -p build
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DTARGET_SIMULATOR=1 -DTARGET_EXTENSION=1 -I$(PLAYDATE_SDK_PATH)/C_API -Isrc '-DCRANK_VERSION="$(shell sed -n "s/^version=//p" device/Source/pdxinfo)"' tests/module.c src/ink.c -lm -ldl -o build/module

smoke: device cartridges download-test module-runner
	./build/module
	python3 scripts/check-device.py build/mock-device.csv
	@if python3 scripts/check-device.py build/mock-short.csv; then exit 1; else echo "Short write rejected as expected"; fi

.PHONY: package
package: smoke catalog
	python3 scripts/package.py

.PHONY: arena
arena: build/bench
	@./build/bench --arena

build/waves.inc: games/blacktide/waves.lua scripts/embed-lua.py
	@mkdir -p build
	@python3 scripts/embed-lua.py $< $@

TIDE_SRC = src/tide.c src/tide_draw.c src/ink.c src/lua_move.c src/world.c
HUB_SRC = $(TIDE_SRC) src/package.c src/session.c src/arcade.c src/cart.c tests/hub.c
build/test-tide: $(TIDE_SRC) tests/tide.c $(HEADERS) Makefile
	$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(TIDE_SRC) tests/tide.c $(LUA_LIBS) -lm -o $@

build/moon.inc: games/moonshift/main.lua scripts/embed-lua.py
	@mkdir -p build
	@python3 scripts/embed-lua.py $< $@ --bytes

build/test-hub: tests/starter.h $(HUB_SRC) $(HEADERS) build/moon.inc Makefile
	$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(HUB_SRC) $(LUA_LIBS) -lm -o $@

# The direct checks run check-game for both fixtures and build the hub once.
.PHONY: qa-showcases
qa-showcases: build/test-hub
	@command -v arm-none-eabi-gcc >/dev/null || { echo "ARM GCC missing. See device/README.md" >&2; exit 1; }
	@python3 scripts/cartridge.py tests/tempo --check
	@echo "Checking hub, Ricochet direct launch and Skywire replay..."
	@MAKEFLAGS=-s python3 tests/direct/check.py ricochet skywire
	@echo "PASS: two games and timing fixture, Ricochet direct launch and Skywire replay"

.PHONY: check-game
check-game: export GAME ?= skywire
check-game: build/test-hub
	python3 scripts/cartridge.py "games/$$GAME" --check

.PHONY: timing-fixture
timing-fixture:
	python3 scripts/cartridge.py tests/tempo

.PHONY: cartridges
cartridges:
	python3 scripts/cartridge.py games/skywire
	python3 scripts/cartridge.py games/ricochet
	python3 scripts/cartridge.py games/sungrid

.PHONY: catalog
catalog:
	python3 scripts/catalog.py

MONO := third_party/monocypher
FEED_SRC := src/package.c src/feed.c $(MONO)/monocypher.c $(MONO)/optional/monocypher-ed25519.c
build/test-feed: tests/feed.c $(FEED_SRC) src/feed.h src/feed_pins.inc src/package.h src/crc32.h Makefile
	@mkdir -p build
	$(CC) $(FLAGS) -O2 -I$(MONO) -I$(MONO)/optional tests/feed.c $(FEED_SRC) -o $@

.PHONY: docker-test
docker-test:
	bash scripts/check-docker.sh

DL_FLAGS = -DTARGET_SIMULATOR=1 -DTARGET_EXTENSION=1 -Idevice -I$(PLAYDATE_SDK_PATH)/C_API -I$(MONO) -I$(MONO)/optional '-DCRANK_VERSION="$(shell sed -n "s/^version=//p" device/Source/pdxinfo)"'
.PHONY: download-test
download-test:
	@mkdir -p build
	$(CC) -std=c11 -Isrc -Wall -Wextra -Werror -O2 $(DL_FLAGS) tests/download.c device/download.c src/ink.c $(FEED_SRC) -lm -o build/download-test
	./build/download-test
ifeq ($(GITHUB_ACTIONS),true)
package: docker-test
endif

.PHONY: game
game: export GAME ?=
game: build/waves.inc build/moon.inc
	python3 scripts/game.py "$$GAME"

.PHONY: game-zips
game-zips: build/waves.inc build/moon.inc
	python3 scripts/game.py both
	python3 tests/game_zips.py

.PHONY: ricochet-budget
ricochet-budget: build/ricochet-budget
	@python3 scripts/cartridge.py games/ricochet >/dev/null
	@./build/ricochet-budget

build/ricochet-budget: $(filter-out tests/hub.c,$(HUB_SRC)) tests/ricochet_budget.c $(HEADERS) build/moon.inc Makefile
	@$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -lm -o $@

.PHONY: check-ricochet-budget
check-ricochet-budget: build/ricochet-budget
	@./build/ricochet-budget --check-budgets

.PHONY: game-candidate
game-candidate: export GAME ?=
game-candidate: build/waves.inc build/moon.inc
	python3 scripts/game_candidate.py "$$GAME"

.PHONY: arm-sizes
arm-sizes: device build/waves.inc build/moon.inc
	@MAKEFLAGS=-s python3 scripts/arm_sizes.py

.PHONY: check-starter
check-starter: build/test-hub
	python3 scripts/cartridge.py games/starter --check
	./build/test-hub --starter build/starter-1.crank

.PHONY: local-game
local-game: export GAME ?=
local-game: build/test-hub
	python3 scripts/game.py --local "$$GAME"

.PHONY: check-local-game
check-local-game: module-runner
	python3 tests/direct/local.py

.PHONY: check-local-dpad
check-local-dpad: device module-runner
	python3 tests/direct/local.py --dpad

.PHONY: lua-memory-pdx
lua-memory-pdx:
	@MAKEFLAGS=-s python3 scripts/lua_memory.py

.PHONY: check-sungrid
check-sungrid: device module-runner
	$(MAKE) local-game GAME=sungrid
	./build/module --sungrid build/local/sungrid/sungrid-1.crank build/local/sungrid/Sungrid.pdx/pdex.so
	python3 tests/sungrid.py

.PHONY: check-relay
check-relay: device module-runner
	$(MAKE) local-game GAME=relay
	./build/module --relay build/local/relay/relay-2.crank build/local/relay/Relay.pdx/pdex.so

.PHONY: check-offline
check-offline: device download-test module-runner
	python3 tests/offline.py

.PHONY: backend-sizes
backend-sizes: build/bench
	@python3 scripts/backend_sizes.py

.PHONY: check-blacktide
check-blacktide: device module-runner build/waves.inc build/moon.inc
	@MAKEFLAGS=-s python3 scripts/blacktide.py

.PHONY: preview-local check-preview
preview-local: export GAME ?=
preview-local: export STEPS ?=
preview-local: device module-runner build/test-hub build/waves.inc build/moon.inc
	python3 scripts/preview.py "$$GAME" "$$STEPS"

check-preview: device module-runner build/test-hub build/waves.inc build/moon.inc
	PYTHONPATH=scripts python3 tests/direct/preview_test.py

.PHONY: check-saves
check-saves:
	PYTHONPATH=scripts python3 tests/save_fixture.py

.PHONY: save-fixture
save-fixture:
	@mkdir -p build
	$(CC) -DTEST_CATALOGS -I"$(FIXTURES)" $(FLAGS) -O2 -I$(MONO) -I$(MONO)/optional tests/save.c src/save.c $(FEED_SRC) -o build/save-test

.PHONY: check-save-pd
check-save-pd:
	PYTHONPATH=scripts python3 tests/save_fixture.py --playdate

.PHONY: save-pd-fixture
save-pd-fixture:
	@mkdir -p build
	$(CC) -DTEST_CATALOGS -I"$(FIXTURES)" -std=c11 -Isrc -Wall -Wextra -Werror -O2 $(DL_FLAGS) -DTEST_PD_SAVE tests/save.c device/save_pd.c src/save.c $(FEED_SRC) -o build/save-pd-test

.PHONY: check-save-update
check-save-update: module-runner
	PYTHONPATH=scripts python3 tests/save_update.py
