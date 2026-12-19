# Supplement either SDK Makefile. Only this temporary Linux build wraps main.c.
.PHONY: state-module
state-module:
	$(SIMCOMPILER) $(DYLIB_FLAGS) -lm -DTARGET_SIMULATOR=1 -DTARGET_EXTENSION=1 $(INCDIR) -I. -o $(OUTPUT) $(PROBE) $(dir $(PROBE))host.c $(filter-out main.c,$(SRC))
