"""A fresh project ID and title must work without a game-specific replay."""
import json
from pathlib import Path
import shutil
from uuid import uuid4

from preview import preview

game = "probe" + uuid4().hex[:10]
project = Path("games") / game
shutil.copytree("games/beacon", project)
try:
    manifest = project / "game.json"
    data = json.loads(manifest.read_text())
    data.update(id=game, title="RADAR")
    manifest.write_text(json.dumps(data))
    out = preview(game, "1:0:- 1:90:- 1:90:A 2:90:A 1:227:- 1:227:A 1:227:B")
    try:
        events = (out / "events.txt").read_text()
        frames = {}
        for host in ("hub", "direct"):
            for tick in (1, 2, 3, 5, 6, 7, 8):
                raw = (out / f"{host}-{tick:04}.pbm").read_bytes()
                header = b"P4\n400 240\n"
                assert raw.startswith(header) and len(raw) == len(header) + 12000
                frames[host,tick] = raw[len(header):]
            assert f"{host}-0003.pbm 1:90:A notes=1 last_hz=587" in events
            assert f"{host}-0005.pbm 2:90:A notes=0" in events
            assert f"{host}-0007.pbm 1:227:A notes=1 last_hz=587" in events
            assert frames[host,6] != frames[host,7]
            assert frames[host,1] != frames[host,2]  # bearing
            assert frames[host,2] != frames[host,3]  # lock
            assert frames[host,3] == frames[host,5]
        # Exclude the direct pause hint and the final host-specific B action.
        for tick in (1, 2, 3, 5, 6, 7):
            assert frames["hub",tick][:229*50] == frames["direct",tick][:229*50]
        assert frames["hub",8] != frames["direct",8]
        print(f"{game}: bearing, lock, held A and distinct B screens passed")
    finally:
        shutil.rmtree(out)
finally:
    shutil.rmtree(project)
