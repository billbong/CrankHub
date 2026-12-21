"""Check repository Markdown links and headings using the Python standard library."""
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit

root = Path(__file__).resolve().parents[1]
entries = ("README.md", "AGENTS.md", "docs/STATUS.md", "docs/ROADMAP.md")
paths = list(root.glob("*.md"))
for directory in ("docs", "games", "pdx-releases", "device", ".agents", "tests", "scripts", "src", "server", "standalone"):
    paths.extend((root / directory).rglob("*.md"))

errors = []
links = []
anchors = {}
for path in paths:
    if "build" in path.relative_to(root).parts or path.is_symlink():
        continue
    headings = anchors[path] = set()
    fenced = False
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if line.startswith(("```", "~~~")):
            fenced = not fenced
            continue
        if fenced:
            continue
        heading = re.match(r"^#{1,6}\s+(.+)", line)
        if heading:
            slug = re.sub(r"[^\w -]", "", heading[1].lower()).replace(" ", "-")
            headings.add(slug)
        for link in re.findall(r"\[[^\]]*\]\(([^)]+)\)", line):
            url = urlsplit(link)
            if not url.scheme and not url.netloc:
                target = (path.parent / unquote(url.path)).resolve() if url.path else path
                links.append((path, number, target, unquote(url.fragment), link))

for entry in entries:
    if root / entry not in anchors:
        errors.append(f"Missing entry point {entry}")
for path, number, target, fragment, link in links:
    if (not target.is_relative_to(root) or not target.exists()
            or (fragment and fragment not in anchors.get(target, set()))):
        errors.append(f"{path.relative_to(root)}:{number}: broken link {link}")
if errors:
    raise SystemExit("\n".join(errors))
print(f"Verified {len(links)} local links across {len(anchors)} Markdown files")
