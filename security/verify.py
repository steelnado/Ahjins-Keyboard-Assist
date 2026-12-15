"""Verify AKA downloads against the signed release catalog without a network."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
KEY = "ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIF1jkJzmJSN69Hdw07AGmsOydACfnZdFuQzZaHpB7LR7"
NAMESPACE = "aka-releases-v1"
IDENTITY = "aka-release"


def catalog(directory=HERE):
    data = (directory / "releases.json").read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        allowed = Path(tmp) / "allowed_signers"
        allowed.write_bytes((IDENTITY + " " + KEY + "\n").encode("ascii"))
        check = subprocess.run(
            ["ssh-keygen", "-Y", "verify", "-f", str(allowed), "-I", IDENTITY,
             "-n", NAMESPACE, "-s", str(directory / "releases.json.sig")],
            input=data, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        )
        if check.returncode:
            raise ValueError("Catalog signature could not be verified. Check the files and OpenSSH version.")
    return json.loads(data)


def digest(path):
    result = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            result.update(chunk)
    return result.hexdigest()


def verify(releases, tag, file):
    if tag not in releases:
        raise ValueError("Unknown release " + tag)
    expected = releases[tag]["assets"].get(file.name)
    if not expected:
        raise ValueError("Unlisted filename for " + tag + " — " + file.name)
    if not file.is_file() or file.is_symlink() or digest(file) != expected:
        raise ValueError("File missing, linked or changed — " + str(file))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag", help="Release tag, e.g. v6.0.0")
    parser.add_argument("files", nargs="+", type=Path, help="Original download filenames")
    args = parser.parse_args()
    try:
        releases = catalog()
        fingerprint = hashlib.sha256(base64.b64decode(KEY.split()[1])).digest()
        print("Verified catalog key SHA256:" + base64.b64encode(fingerprint).decode().rstrip("="))
        for file in args.files:
            verify(releases, args.tag, file)
    except (OSError, ValueError) as error:
        print("NOT VERIFIED —", error, file=sys.stderr)
        return 1
    print("Verified", args.tag, "—", ", ".join(f.name for f in args.files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
