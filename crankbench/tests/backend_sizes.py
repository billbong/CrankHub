"""Check pursuit parity on Linux, then link two isolated ARM ELFs."""
from subprocess import check_output, run
from tempfile import TemporaryDirectory
import sys


def output(*args):
    return check_output(args, text=True).strip()


def measure(backend):
    with TemporaryDirectory(dir="build") as work:
        run(["make", "-s", "-C", work, "-f", "../../crankbench/tests/backend_size.mk",
             "BACKEND=" + backend, "build/pdex.elf"], check=True, stdout=sys.stderr)
        elf = work + "/build/pdex.elf"
        names = {line.split()[-1] for line in
                 output("arm-none-eabi-nm", "--defined-only", elf).splitlines()}
        shared = {"eventHandlerShim", "arena_init", "arena_draw", "arena_hash"}
        native = {"arena_native"}
        lua = {"lua_newstate", "lua_arena_begin", "lua_arena_step", "lua_arena_export", "lua_end"}
        required, excluded = (native, lua) if backend == "AI_C" else (lua, native)
        missing = (shared | required) - names
        extra = (excluded | {"arena_vm"}) & names
        if missing or extra:
            raise SystemExit(f"{backend} missing {missing}, unexpected {extra}")
        row = output("arm-none-eabi-size", "-B", elf).splitlines()[-1]
        return tuple(map(int, row.split()[:3]))


expected = output(sys.executable, "crankbench/tests/arena_reference.py")
if output("./build/bench", "--verify-arena") != expected:
    raise SystemExit("Host pursuit replay differs from independent reference")
print(expected, file=sys.stderr)
c = measure("AI_C")
lua = measure("AI_LUA")
print("backend,text_bytes,data_bytes,bss_bytes")
print("C", *c, sep=",")
print("Lua", *lua, sep=",")
print("Lua-C", *(b - a for a, b in zip(c, lua)), sep=",")
