#!/usr/bin/env python3
"""Local Git checks for the AKA source checkout. No files leave this script."""
import os
from pathlib import Path
import re
import subprocess
import sys

REPO = "steelnado/Ahjins-Keyboard-Assist"
DESTINATIONS = {prefix + REPO + suffix
                for prefix in ("https://github.com/", "git@github.com:", "ssh://git@github.com/")
                for suffix in ("", ".git")}
PRIVATE_NAMES = {
    ".env", "aks_pass", "local.properties", "key.properties", "settings.txt", "custom.txt",
    "sentences.txt", "modes.txt", "id_rsa", "id_ed25519", "aka-ed25519", ".npmrc", ".netrc",
}
CREDENTIAL = re.compile(
    rb"-----BEGIN (?:[A-Z0-9 ]+ )?PRIVATE KEY-----|"
    rb"\b(?:gh[pousr]_[A-Za-z0-9]{32,}|github_pat_[A-Za-z0-9_]{50,})\b|"
    rb"(?im:^\s*(?:export\s+)?(?:AKS_PASS|GH_TOKEN|GITHUB_TOKEN)\s*=\s*"
    rb"['\"]?(?![$'\"\s#])[^'\"\s]{4,})"
)


def git(*args):
    return subprocess.check_output(["git", *args])


def sensitive(name):
    path = Path(name.lower())
    return (path.name in PRIVATE_NAMES or path.name.startswith(".env.") or
            "signing" in path.parts or path.suffix in {
                ".jks", ".p12", ".pfx", ".pem", ".key", ".keystore", ".mobileprovision"
            })


def scan(tree=None):
    # Inspect actual staged blobs, including forced additions to ignored paths.
    diff = ["diff", "--cached"] if tree is None else ["diff-tree", "--root", "-r", "-m", "--no-commit-id", tree]
    raw = git(*diff, "--raw", "-z", "--no-abbrev", "--no-renames", "--diff-filter=AMT").split(b"\0")
    for header, name in zip(raw[::2], raw[1::2]):
        path = os.fsdecode(name)
        mode, oid = header.split()[1::2]
        if sensitive(path) or mode == b"160000" or CREDENTIAL.search(git("cat-file", "blob", oid)):
            raise ValueError("Review private data or unexpected submodule in " + repr(path))


def check_refs(lines):
    seen = set()
    for line in lines:
        _, new, ref, old = line.split()
        existing = bool(old.strip("0"))
        deleting = not new.strip("0")
        if existing and ref.startswith("refs/tags/") and old != new:
            raise ValueError("Cannot replace or delete an existing release tag.")
        if ref == "refs/heads/main" and (deleting or (existing and subprocess.call(
                ["git", "merge-base", "--is-ancestor", old, new]) != 0)):
            raise ValueError("Cannot delete or force-update main.")
        if deleting:
            continue
        if not ref.startswith(("refs/heads/", "refs/tags/")):
            raise ValueError("Unexpected source repository reference.")
        revisions = [new + "^{commit}"] + (["^" + old] if existing else [])
        for item in git("rev-list", *revisions).splitlines():
            if item not in seen:
                scan(item.decode("ascii"))
                seen.add(item)


def check_remote(url):
    if url not in DESTINATIONS:
        raise ValueError("Push destination differs from the official AKA origin.")


if __name__ == "__main__":
    try:
        if Path(sys.argv[0]).name == "pre-push":
            check_remote(sys.argv[2])
            check_refs(sys.stdin)
        else:
            scan()
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print("AKA Git check stopped —", error, file=sys.stderr)
        sys.exit(1)
