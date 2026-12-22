"""Read-only mirror of the catalog snapshots and game files. No API credentials or write routes."""
import os
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import re

ROOT = Path(os.environ.get("FEED_DIR", "feed"))


class Mirror(BaseHTTPRequestHandler):
    def do_GET(self):
        if not re.fullmatch(r"/feed/(index|live|library|runtime|dev-[1-9][0-9]{0,3}|[a-z][a-z0-9]{0,14}-[1-9][0-9]{0,3}\.crank)\.txt", self.path):
            return self.send_error(404)
        path = ROOT / self.path.split("/")[-1]
        if path.is_symlink() or not path.is_file() or path.stat().st_size > 24000:
            return self.send_error(404)
        data = path.read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", "text/plain")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)


if __name__ == "__main__":
    with ThreadingHTTPServer(("0.0.0.0", 8080), Mirror) as server:
        server.serve_forever()
