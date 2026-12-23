include Makefile
BENCH_SRC := $(wildcard crankbench/src/bench/*.c) src/lua_runtime.c
BENCH_HEADERS := $(wildcard crankbench/src/bench/*.h)
BENCH_VERSION := $(shell sed -n 's/^version=//p' crankbench/device/Source/pdxinfo)
build/bench-sanitize: private HOST_FLAGS := $(FLAGS) $(SAN_FLAGS)
build/bench build/bench-sanitize: $(BENCH_SRC) $(HOST_DEPS) $(BENCH_HEADERS) crankbench/tests/targets.mk
	@mkdir -p build
	$(CC) $(HOST_FLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -o $@

.PHONY: check bench-smoke
check: build/bench build/bench-sanitize
	python3 crankbench/tests/check.py ./build/bench
	python3 crankbench/tests/check.py ./build/bench-sanitize

bench-smoke:
	$(MAKE) -C crankbench/device all
	@mkdir -p build
	$(CC) $(filter-out -Wpedantic,$(FLAGS)) -Icrankbench/src -O2 -DTARGET_SIMULATOR=1 -DTARGET_EXTENSION=1 -I$(PLAYDATE_SDK_PATH)/C_API '-DCRANK_VERSION="$(BENCH_VERSION)"' crankbench/tests/device.c -ldl -o build/bench-module
	./build/bench-module
	python3 crankbench/tests/check-device.py build/mock-device.csv
	@if python3 crankbench/tests/check-device.py build/mock-short.csv; then exit 1; else echo "Short write rejected as expected"; fi

.PHONY: bench
bench: build/bench
	@./build/bench

.PHONY: arena
arena: build/bench
	@./build/bench --arena

.PHONY: ricochet-budget
ricochet-budget: build/ricochet-budget
	@python3 scripts/cartridge.py games/ricochet >/dev/null
	@./build/ricochet-budget

build/ricochet-budget: $(HUB_SRC) crankbench/tests/ricochet_budget.c $(HOST_DEPS) $(EMBEDDED) crankbench/tests/targets.mk
	@$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -lm -o $@

.PHONY: check-ricochet-budget
check-ricochet-budget: build/ricochet-budget
	@./build/ricochet-budget --check-budgets

.PHONY: arm-sizes
arm-sizes: device $(EMBEDDED)
	@MAKEFLAGS=-s PYTHONPATH=scripts python3 crankbench/tests/arm_sizes.py

.PHONY: lua-memory-pdx
lua-memory-pdx: module-runner cartridges
	@MAKEFLAGS=-s python3 crankbench/tests/lua_memory.py

.PHONY: backend-sizes
backend-sizes: build/bench
	@python3 crankbench/tests/backend_sizes.py

.PHONY: undertow-budget lantern-budget lockmere-budget
undertow-budget lantern-budget lockmere-budget: build/game-budget
	@python3 scripts/cartridge.py games/$(patsubst %-budget,%,$@) >/dev/null
	@./build/game-budget $(patsubst %-budget,%,$@)

build/game-budget: $(HUB_SRC) crankbench/tests/game_budget.c $(HOST_DEPS) $(EMBEDDED) crankbench/tests/targets.mk
	@$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -lm -o $@
