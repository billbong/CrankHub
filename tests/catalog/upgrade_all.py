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
    batch = work / "batch"
    (batch / "Cartridges").mkdir(parents=True)
    for source in map(Path, argv[1:]):
        catalog = read_catalog(source)
        assert len(catalog)==8
        names = ",".join(name.name for name,_ in catalog.values())
        run([root/"build/module","--library",hub,"replace-batch",source.resolve(),names],
            cwd=batch,check=True)
        for title, (name, data) in catalog.items():
            run([root/"build/module","--library",hub,"replace-all",source.resolve(),name],
                cwd=work,check=True)
            assert (batch/"Cartridges"/name).read_bytes()==data
            assert (batch/"Evidence"/name).read_bytes()==(source/"runtime.txt").read_bytes()
            assert (carts/name).read_bytes()==data
            assert (work/"Evidence"/name).read_bytes()==(source/"runtime.txt").read_bytes()
        assert {file.name for file in carts.iterdir()}=={name.name for name,_ in catalog.values()}
        record,=(work/"Saves").glob("*-raydash.sav")
        assert int.from_bytes(record.read_bytes()[152:156],"little")==5<<20 | 3200
        assert {file.name for file in (batch/"Cartridges").iterdir()}=={name.name for name,_ in catalog.values()}
    run([root/"build/module","--library",hub,"replace-offline","-","-"],cwd=batch,check=True)
    run([root/"build/module","--library",hub,"replace-offline","-","-"],cwd=work,check=True)
    print("All eight installs and updates passed, Raydash record retained offline")
