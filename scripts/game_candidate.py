"""Stage one local ARM candidate from a clean Git checkout. Never publish."""
import argparse
import hashlib
import subprocess

from game import ROOT, build_game, sideload

# Each standalone game has its own identity, SemVer and build sequence.
CANDIDATES = {
    "skywire": ("com.bruu.skywire", "0.1.0", 1),
    "ricochet": ("com.bruu.ricochet", "0.1.0", 1),
}


def candidate(game):
    bundle, version, build = CANDIDATES[game]
    label = f"{version}-{build}"
    output = ROOT / "build/candidates" / game / label
    if output.exists() or output.is_symlink():
        raise SystemExit(f"Candidate already exists: {output}")
    if subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT):
        raise SystemExit("Build candidates from a clean checkout")
    commit, epoch = subprocess.check_output(
        ["git", "log", "-1", "--format=%H %ct"], cwd=ROOT, text=True).split()
    metadata = [f"name={game.title()}", "author=Bill B.", f"bundleID={bundle}",
                f"version={version}", f"buildNumber={build}"]
    with build_game(game, metadata=metadata) as (_, package, pdx):
        # SDK buildtime uses seconds since 2000-01-01 UTC. Pin it to the source.
        manifest = pdx / "pdxinfo"
        lines = manifest.read_text().splitlines()
        fields = dict(line.split("=", 1) for line in lines)
        if len(fields) != len(lines) or not fields.get("buildtime", "").isdigit():
            raise ValueError("Unexpected SDK manifest")
        fields["buildtime"] = str(int(epoch) - 946684800)
        manifest.write_text("".join(f"{key}={value}\n" for key, value in fields.items()))
        archive = sideload(pdx, version=label)
        digest = hashlib.sha256(archive.read_bytes()).hexdigest()
        output.parent.mkdir(parents=True, exist_ok=True)
        package.parent.rename(output)
        print(f"{commit}  {digest}  {(output / archive.name).relative_to(ROOT)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", choices=CANDIDATES)
    candidate(parser.parse_args().game)
