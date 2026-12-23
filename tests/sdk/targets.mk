# Linux SDK mock and launcher entry points. Run mutating replays in sequence.
.PHONY: check-library
check-library:
	$(MAKE) check-capacity
	$(MAKE) check-offline
	$(MAKE) check-sungrid
	$(MAKE) check-saves
	$(MAKE) check-save-pd
	$(MAKE) check-save-update

.PHONY: smoke module-runner
module-runner:
	@mkdir -p build
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DTARGET_SIMULATOR=1 -DTARGET_EXTENSION=1 -I$(PLAYDATE_SDK_PATH)/C_API -Isrc tests/sdk/module.c src/ink.c -lm -ldl -o build/module

smoke: device cartridges download-test module-runner
	./build/module
	@if grep -aEq 'BENCHMARKS|logic_p50_us|AVG FPS|MAX MS|cart-lua closed|arena_native' device/build/pdex.elf device/CrankHub.pdx/pdex.so; then echo "Unexpected diagnostics in Hub"; exit 1; fi

DL_FLAGS = -DTARGET_SIMULATOR=1 -DTARGET_EXTENSION=1 -Idevice -I$(PLAYDATE_SDK_PATH)/C_API $(MONO_FLAGS)
.PHONY: download-test
download-test:
	@mkdir -p build
	$(CC) -std=c11 -Isrc -Wall -Wextra -Werror -O2 $(DL_FLAGS) tests/catalog/download.c device/download.c device/receipt.c src/arcade.c src/ink.c $(FEED_SRC) -lm -o build/download-test
	./build/download-test

# The direct checks run check-game for both fixtures and build the hub once.
.PHONY: qa-showcases
qa-showcases: build/test-hub
	@command -v arm-none-eabi-gcc >/dev/null || { echo "ARM GCC missing. See docs/DEVELOPMENT.md" >&2; exit 1; }
	@python3 scripts/cartridge.py tests/games/tempo --check
	@echo "Checking hub, Ricochet direct launch and Skywire replay..."
	@MAKEFLAGS=-s python3 tests/direct/check.py ricochet skywire
	@echo "PASS: two games and timing fixture, Ricochet direct launch and Skywire replay"

.PHONY: check-local-game
check-local-game: module-runner
	python3 tests/direct/local.py

.PHONY: check-local-dpad
check-local-dpad: device module-runner
	python3 tests/direct/local.py --dpad

.PHONY: check-sungrid
check-sungrid: device module-runner
	$(MAKE) local-game GAME=sungrid
	./build/module --sungrid build/local/sungrid/sungrid-2.crank build/local/sungrid/Sungrid.pdx/pdex.so
	PYTHONPATH=scripts python3 tests/games/sungrid.py

.PHONY: check-relay
check-relay: device module-runner
	$(MAKE) local-game GAME=relay
	./build/module --relay build/local/relay/relay-4.crank build/local/relay/Relay.pdx/pdex.so

.PHONY: check-offline
check-offline: device download-test module-runner
	python3 tests/catalog/offline.py

.PHONY: check-blacktide
check-blacktide: device module-runner $(EMBEDDED)
	@MAKEFLAGS=-s python3 tests/direct/blacktide.py

.PHONY: check-preview
check-preview: device module-runner build/test-hub $(EMBEDDED)
	PYTHONPATH=scripts python3 tests/direct/preview_test.py

.PHONY: check-save-pd
check-save-pd:
	PYTHONPATH=scripts python3 tests/saves/save_fixture.py --playdate

.PHONY: save-pd-fixture
save-pd-fixture:
	@mkdir -p build
	$(CC) -DTEST_CATALOGS -I"$(FIXTURES)" -std=c11 -Isrc -Wall -Wextra -Werror -O2 $(DL_FLAGS) -DTEST_PD_SAVE tests/saves/save.c device/save_pd.c device/receipt.c src/save.c $(FEED_SRC) -o build/save-pd-test

.PHONY: check-save-update
check-save-update: module-runner device download-test
	PYTHONPATH=scripts python3 tests/saves/save_update.py

.PHONY: check-undertow
check-undertow: device module-runner
	$(MAKE) local-game GAME=undertow
	./build/module --undertow build/local/undertow/undertow-3.crank build/local/undertow/Undertow.pdx/pdex.so

.PHONY: check-capacity
check-capacity: device module-runner
	python3 tests/catalog/stack.py
	PYTHONPATH=scripts python3 tests/catalog/library.py
	python3 tests/catalog/reinstall.py
	PYTHONPATH=scripts python3 tests/catalog/compatibility.py
	PYTHONPATH=scripts python3 tests/catalog/undertow.py
	PYTHONPATH=scripts python3 tests/catalog/raydash.py
	PYTHONPATH=scripts python3 tests/catalog/lantern.py
	PYTHONPATH=scripts python3 tests/catalog/relay.py
	python3 tests/games/builtins.py
	PYTHONPATH=scripts python3 tests/catalog/after_raydash.py
	PYTHONPATH=scripts python3 tests/catalog/lockmere.py

.PHONY: check-lantern
check-lantern: device module-runner
	$(MAKE) local-game GAME=lantern
	./build/module --lantern build/local/lantern/lantern-2.crank build/local/lantern/Lantern.pdx/pdex.so

.PHONY: check-raydash
check-raydash: device module-runner
	$(MAKE) local-game GAME=raydash
	./build/module --raydash build/local/raydash/raydash-2.crank build/local/raydash/Raydash.pdx/pdex.so

.PHONY: check-lockmere
check-lockmere: device module-runner
	$(MAKE) local-game GAME=lockmere
	./build/module --lockmere build/local/lockmere/lockmere-2.crank build/local/lockmere/Lockmere.pdx/pdex.so
