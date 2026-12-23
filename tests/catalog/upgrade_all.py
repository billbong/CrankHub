"""Install the previous library, upgrade every row, then reopen offline."""
from pathlib import Path
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory

from publish_game import read_catalog

root = Path.cwd()
hub = root / "device/CrankHub.pdx/pdex.so"
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    carts = work / "Cartridges"
    carts.mkdir()
    for source in map(Path, argv[1:]):
        catalog = read_catalog(source)
        assert len(catalog)==8
        for title, (name, data) in catalog.items():
            run([root/"build/module","--library",hub,"replace-all",source.resolve(),name],
                cwd=work,check=True)
            assert (carts/name).read_bytes()==data
            assert (work/"Evidence"/name).read_bytes()==(source/"runtime.txt").read_bytes()
        assert {file.name for file in carts.iterdir()}=={name.name for name,_ in catalog.values()}
        record,=(work/"Saves").glob("*-raydash.sav")
        assert int.from_bytes(record.read_bytes()[152:156],"little")==5<<20 | 3200
    run([root/"build/module","--library",hub,"replace-offline","-","-"],cwd=work,check=True)
    print("All eight installs and updates passed, Raydash record retained offline")
