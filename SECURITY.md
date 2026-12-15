# Security and release verification

## Verify a download

Use the [official releases](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases). Keep the original filename. Several historical releases use the same filenames, so use the exact tag shown in the [changelog](CHANGELOG.md).

The release verification key is Ed25519. Compare this fingerprint with a trusted copy obtained separately from the download site. Save it outside the repository for future checks.

```text
SHA256:rZ2DTCszDdqRe7qQluTpv+Vdl0WtHzJtIUUlGGVS2JU
```

From a trusted copy of this repository, use Python 3.8 or later and OpenSSH with `ssh-keygen -Y verify`. The verifier runs offline. It checks the catalog signature before reading the file hashes, then compares the tag, filename and SHA-256 digest. It never opens an app or extracts an installer.

**Mac or Linux**

```sh
python3 security/verify.py v6.0.0 ~/Downloads/AKA-6.0-Mac-public.zip
```

**Windows PowerShell**

```powershell
py -3 security/verify.py v6.0.0 "$HOME\Downloads\AKA-6.0-Windows.zip"
```

For Android, check the APK on a computer before copying it to the phone. Substitute `AKA-6.0-Android-public.apk` in the appropriate command. Stop if the command fails, reports a different key or cannot find an exact match.

### Independent check

To verify without running project code, copy the public key below into a trusted file called `aka_signers`. Use the complete line.

```text
aka-release ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIF1jkJzmJSN69Hdw07AGmsOydACfnZdFuQzZaHpB7LR7
```

Run this in macOS Terminal or Windows Command Prompt from the repository root.

```sh
ssh-keygen -Y verify -f aka_signers -I aka-release -n aka-releases-v1 -s security/releases.json.sig < security/releases.json
```

Check the fingerprint in the success message. Compare the [hash of your local file](docs/SOURCE.md#release-archive) with the entry for the exact tag and filename in [releases.json](security/releases.json). The `commit` field identifies the archived source snapshot. GitHub-generated source downloads are outside this catalog.

### What the signature covers

The 6.0 Mac and Android downloads marked `-public` are rebuilds with local development paths removed. The earlier Mac 5.0, 5.1 and 6.0 builds and Android 1.0 and 6.0 builds include a developer build path in runtime diagnostics. This is a path from compilation on the development machine. The archived files remain available with their original checksums.

The original catalog was signed after the archive was reconstructed. It records which files the project recognizes today. It cannot establish the authorship of an older executable, prove a binary was built from the tagged source, or guarantee that software is safe. The [changelog](CHANGELOG.md) documents gaps in the source history.

The Windows app is unsigned, Mac builds use local signing without notarization, and the Android APK uses a local signing certificate. The catalog signature is separate from these platform checks. Use a trusted verifier and key. An attacker controlling a download site could replace both a file and the instructions next to it.

## Keyboard privacy

The keyboard processes input on the device. Saved sentence pairs are stored in plain text. Pause desktop assistance or switch keyboards for private fields. Rewrites can change meaning and automatic sending can deliver them immediately. [Preview important messages](README.md#quick-start) before sending.

## Report a security problem

Use [GitHub’s private vulnerability form](https://github.com/steelnado/Ahjins-Keyboard-Assist/security/advisories/new). Include the release tag, platform, affected component and a minimal reproduction with invented text. Never include private chats, passwords, signing keys or access tokens. If private reporting is unavailable, request a private contact through an issue without posting the vulnerability details.
