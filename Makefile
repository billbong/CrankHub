# Public commands. Host compiles, SDK replays live in tests/.
.DEFAULT_GOAL := help
.PHONY: help
help:
	@echo "CrankHub  |  run from the repository root"
	@echo "  make test sanitize           Host regression suite and sanitizers"
	@echo "  make check-docs              Check local links and entry points"
	@echo "  make check-game GAME=relay   Validate a trusted Lua game"
	@echo "  make check-lantern           Sail through the scrolling map on both hosts (SDK)"
	@echo "  make check-raydash           Replay swept contacts on both hosts (SDK)"
	@echo "  make check-undertow          Replay the sprite game on both hosts (SDK)"
	@echo "  make publish-game GAME=id    Publish a reviewed game to origin/catalog"
	@echo "  make local-game GAME=relay   Build a cartridge and test PDX (SDK)"
	@echo "  make package                 Build and smoke-test the Hub ZIP (SDK)"
	@echo "  make check-library           Downloads, offline play and saves (SDK)"
	@echo "  make docker-test             Test the local catalog mirror"
	@echo "  See docs/DEVELOPMENT.md for setup and specialist checks."

CC ?= cc
LUA_CFLAGS ?= $(shell pkg-config --cflags lua5.4)
LUA_LIBS ?= $(shell pkg-config --libs lua5.4)
FLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -Isrc -Ibuild
HEADERS := $(wildcard src/*.h)
EMBEDDED := build/waves.inc build/moon.inc
TIDE_SRC := src/tide.c src/tide_draw.c src/tide_waves.c src/ink.c src/lua_runtime.c
HUB_SRC := $(TIDE_SRC) src/package.c src/session.c src/arcade.c src/cart.c
MONO := third_party/monocypher
FEED_SRC := src/package.c src/feed.c $(MONO)/monocypher.c $(MONO)/optional/monocypher-ed25519.c

include tests/host.mk
include tests/sdk/targets.mk

.PHONY: clean device package docker-test
clean:
	rm -rf build

device:
	$(MAKE) -C device all

package: smoke catalog
	python3 scripts/package.py

ifeq ($(GITHUB_ACTIONS),true)
package: docker-test check-undertow check-raydash check-lantern check-lockmere check-capacity
endif

docker-test:
	bash scripts/check-docker.sh

build/waves.inc: games/blacktide/waves.lua scripts/embed-lua.py
	@mkdir -p build
	@python3 scripts/embed-lua.py $< $@

build/moon.inc: games/moonshift/main.lua scripts/embed-lua.py
	@mkdir -p build
	@python3 scripts/embed-lua.py $< $@ --bytes

.PHONY: cartridges catalog check-game game local-game preview-local game-zips game-candidate
cartridges:
	python3 scripts/cartridge.py --catalog

catalog:
	python3 scripts/catalog.py

check-game: export GAME ?= skywire
check-game: build/test-hub
	python3 scripts/cartridge.py "games/$$GAME" --check

game: export GAME ?=
game: $(EMBEDDED)
	python3 scripts/game.py "$$GAME"

local-game: export GAME ?=
local-game: build/test-hub
	python3 scripts/game.py --local "$$GAME"

preview-local: export GAME ?=
preview-local: export STEPS ?=
preview-local: device module-runner build/test-hub $(EMBEDDED)
	python3 scripts/preview.py "$$GAME" "$$STEPS"

game-zips: $(EMBEDDED)
	python3 scripts/game.py both
	python3 tests/release/game_zips.py

game-candidate: export GAME ?=
game-candidate: $(EMBEDDED)
	python3 scripts/game_candidate.py "$$GAME"

.PHONY: publish-game
publish-game: export GAME ?=
publish-game: build/test-hub
	python3 scripts/publish_game.py "$$GAME"
