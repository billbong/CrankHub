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

build/ricochet-budget: $(HUB_SRC) tests/bench/ricochet_budget.c $(HOST_DEPS) $(EMBEDDED) tests/bench/targets.mk
	@$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -lm -o $@

.PHONY: check-ricochet-budget
check-ricochet-budget: build/ricochet-budget
	@./build/ricochet-budget --check-budgets

.PHONY: arm-sizes
arm-sizes: device $(EMBEDDED)
	@MAKEFLAGS=-s PYTHONPATH=scripts python3 tests/bench/arm_sizes.py

.PHONY: lua-memory-pdx
lua-memory-pdx:
	@MAKEFLAGS=-s python3 tests/bench/lua_memory.py

.PHONY: backend-sizes
backend-sizes: build/bench
	@python3 tests/bench/backend_sizes.py

.PHONY: undertow-budget
undertow-budget: build/undertow-budget
	@python3 scripts/cartridge.py games/undertow >/dev/null
	@./build/undertow-budget

build/undertow-budget: $(HUB_SRC) tests/bench/undertow.c $(HOST_DEPS) $(EMBEDDED) tests/bench/targets.mk
	@$(CC) $(FLAGS) -O2 $(CFLAGS) $(LUA_CFLAGS) $(filter %.c,$^) $(LUA_LIBS) -lm -o $@
