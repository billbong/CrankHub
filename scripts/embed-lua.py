"""Generate a private C string from the trusted game script before compiling."""
import json
from pathlib import Path
import sys
source = Path(sys.argv[1]).read_text(encoding="ascii")
out = Path(sys.argv[2])
if "--bytes" in sys.argv:
    out.write_text("".join(",".join(str(ord(c)) for c in source[i:i+24]) + ",\n"
                           for i in range(0, len(source), 24)))
else:
    out.write_text(json.dumps(source) + "\n")
