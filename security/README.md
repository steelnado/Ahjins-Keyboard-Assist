# Maintainer checks

[Download verification](../SECURITY.md) · [Build guide](../docs/SOURCE.md) · [Release history](../CHANGELOG.md)

## Protect the checkout

[guard.py](guard.py) is an optional local Git hook for the official maintainer checkout. It checks staged blobs and incoming changes to be pushed for common key filenames, personal settings, private-key headers and several token patterns. It blocks pushes to unexpected remotes, replacement of existing tags, and deletion or non-fast-forward updates of `main`.

Review the script before installing. Only install it in a checkout pointing to the official repository. It will block pushes to a personal fork. If you already use hooks, integrate the checks manually. The following commands assume no existing hooks or custom hooks path.

```sh
test ! -e .git/hooks/pre-commit && install -m 755 security/guard.py .git/hooks/pre-commit
test ! -e .git/hooks/pre-push && install -m 755 security/guard.py .git/hooks/pre-push
```

Hooks are local and can be bypassed. They cannot detect every secret. Inspect the exact staged diff before committing, and keep signing keys, passwords, personal typing rules and private drafts outside the repository.

## Maintain the release catalog

1. Keep the original release files grouped in one directory per tag outside the checkout. Include all checksum lists, including the supplemental list for the 6.0 public builds. Check the contents of archives for personal files, credentials and absolute build paths.
2. Compare the file hashes with the independently reviewed build outputs and the GitHub release digests. Check the tag commits. Preserve historical release files.
3. Generate a candidate with `python3 security/catalog.py /path/to/archive > candidate.json`. Review the diff against `security/releases.json`. Investigate unexpected changes.
4. Sign the reviewed candidate from a trusted machine with the dedicated release key. Keep the private key outside the checkout. Store an encrypted backup separately from the machine and keep the Android signing key separate.

```sh
ssh-keygen -Y sign -f "$AKA_RELEASE_KEY" -n aka-releases-v1 candidate.json
```

Replace `security/releases.json` and `security/releases.json.sig` together with the reviewed candidate and its signature. Run the [offline verifier](../SECURITY.md) against the new downloads before committing. Never add a private signing key to source control or release assets.

If the key is compromised, stop using it, announce the affected releases, and share a replacement fingerprint through an independently trusted channel.
