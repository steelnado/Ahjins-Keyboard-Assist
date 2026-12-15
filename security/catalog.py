"""Build an unsigned candidate from release records, local files and Git tags."""
import json
from pathlib import Path
import subprocess
import sys
from verify import HERE, digest

ROOT = HERE.parent


def build(archives):
    result = {}
    for record in sorted((ROOT / "releases").glob("*/SHA256.txt")):
        tag = record.parent.name
        assets = {}
        for checksums in sorted(record.parent.glob("*SHA256.txt")):
            assets[checksums.name] = digest(checksums)
            for line in checksums.read_text(encoding="utf-8").splitlines():
                expected, name = line.split("  ", 1)
                if name in assets or Path(name).name != name or not name:
                    raise ValueError("Invalid or duplicate filename in " + tag)
                assets[name] = expected
        folder = archives / tag
        if set(assets) != {p.name for p in folder.iterdir()}:
            raise ValueError("Unexpected or missing download in " + tag)
        for name, expected in assets.items():
            path = folder / name
            if not path.is_file() or path.is_symlink() or digest(path) != expected:
                raise ValueError("Archive mismatch — " + str(path))
        commit = subprocess.check_output(
            ["git", "rev-parse", "--verify", "refs/tags/" + tag + "^{commit}"],
            cwd=ROOT, text=True,
        ).strip()
        result[tag] = {"commit": commit, "assets": assets}
    if not result:
        raise ValueError("No releases found")
    return result


if __name__ == "__main__":
    print(json.dumps(build(Path(sys.argv[1])), indent=2, sort_keys=True))
