# Run from the repository root for access to shared engine sources.
.DEFAULT_GOAL := check
.PHONY: check smoke bench arena ricochet-budget check-ricochet-budget undertow-budget lantern-budget lockmere-budget backend-sizes arm-sizes lua-memory-pdx
check smoke bench arena ricochet-budget check-ricochet-budget undertow-budget lantern-budget lockmere-budget backend-sizes arm-sizes lua-memory-pdx:
	@$(MAKE) --no-print-directory -C .. -f crankbench/tests/targets.mk $(patsubst smoke,bench-smoke,$@)
