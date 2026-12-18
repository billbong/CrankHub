"""Generate a private C string from the trusted game script before compiling."""
import json
from pathlib import Path
import sys
source = Path(sys.argv[1]).read_text(encoding="ascii")
Path(sys.argv[2]).write_text(json.dumps(source) + "\n")
