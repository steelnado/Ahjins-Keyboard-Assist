# Source code guide

[Project home](../README.md) · [File map](#file-map) · [Build](#build) · [Tests](#tests) · [Release archive](#release-archive)

## Get the code

For ongoing work, clone the repository.

```sh
git clone https://github.com/steelnado/Ahjins-Keyboard-Assist.git
cd Ahjins-Keyboard-Assist
```

For a specific version, [browse the 6.0 tag](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v6.0.0) or [download the packaged 6.0 source](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Source.zip). App downloads bundle the model. Source downloads omit the model, runtime dependencies and private signing keys.

## File map

| Task | Files | What to look for |
| --- | --- | --- |
| Change desktop behavior | [mac.m](../mac.m) · [app.c](../app.c) | Mac menu bar, Windows tray, keyboard events and text delivery |
| Adjust desktop autocorrect | [engine.h](../engine.h) · [slang.h](../slang.h) · [config.h](../config.h) | Missing-letter corrections, protected shorthand and settings |
| Edit a writing style | [styles.h](../styles.h) · [voices.h](../voices.h) · [examples.h](../examples.h) | Mode names, voice rules, reference pairs and saved sentences |
| Investigate a held result | [ai-text.h](../ai-text.h) · [rewrite-tests.c](../rewrite-tests.c) | Sentence boundaries, generation attempts and acceptance checks |
| Trace a pending desktop send | [draft.h](../draft.h) · [worker.h](../worker.h) | Draft tracking, the Enter queue and cancellation of obsolete work |
| Inspect model loading | [infer.c](../infer.c) · [infer.h](../infer.h) · [Android implementation](../Android/core/infer.c) | llama.cpp initialization and generation |
| Change Android behavior | [Keyboard.java](../Android/src/Keyboard.java) · [Home.java](../Android/src/Home.java) · [Ui.java](../Android/src/Ui.java) | Input sessions, editor actions, preview and settings |
| Edit Android shortcuts or saved replies | [Words.java](../Android/src/Words.java) · [Saved.java](../Android/src/Saved.java) | Keyboard corrections, mode labels and saved pairs |
| Trace Android inference | [Local.java](../Android/src/Local.java) · [bridge.c](../Android/bridge.c) · [core](../Android/core/) | Background worker, Java-to-C calls and native rewrite code |
| Find branding assets | [Logo](AKA-Logo.png) · [macOS icon](../AKA.icns) · [Windows icon](../AKA.ico) · [Android resources](../Android/res/) | App icons and platform resources |

**Editing shared behavior** — Android builds its own copies of the native files in [Android/core](../Android/core/). An edit at the repository root alone will only change desktop behavior. Compare the relevant files before porting a change. The two versions of `infer.c` contain platform-specific code. Keep the mode order in `Words.java` aligned with the C style IDs.

## How a message is rewritten

1. Desktop tracks a line as the user types. Android requests a draft from the active editor. Normal autocorrect skips model generation.
2. The selected style determines the saved replies and examples to check. An exact match can resolve the whole draft or a single sentence.
3. The local model rewrites remaining sentences. AKA checks candidates and retries when needed. If a sentence still fails, the tracked message stays unsent.
4. The app assembles one result. A pending request can be cancelled before delivery. Desktop simulates Return, whose meaning depends on the receiving app. Android checks the active input session and uses the editor’s Send action when available.

## Build

The provided scripts use a macOS host. Run desktop commands from the repository root and Android commands inside `Android/`. The dependency scripts fetch the pinned LiquidAI LFM2.5-350M-QAD-Q4_0 model and llama.cpp b13267, then verify downloads with SHA-256. Normal app use is offline.

| Target | Instructions | Output with the documented commands |
| --- | --- | --- |
| macOS universal | [Desktop toolchain and scripts](../BUILD.md#building-from-this-source-archive) | `../mac-build/AKA.app` |
| Windows x64 | [Cross-compile with Zig 0.13.0](../BUILD.md#building-from-this-source-archive) | `../windows-build/AKA.exe` plus model and DLLs |
| Android ARM64 | [SDK, NDK and signing setup](../Android/README.md#rebuild-on-macos) | `Android/build/AKS.apk` |

Desktop dependencies live in `../ai/` relative to the repository root. Android dependencies live in `ai/` inside the repository. Android retains the historical AKS package name and output filename. Use your own local signing key and keep it outside the repository.

## Tests

Run the following from the repository root with Clang installed. These checks need no downloaded model or active chat app. They write the test executables to a temporary directory and stop at the first failure.

```sh
(
  set -e
  output=$(mktemp -d)
  for suite in tests style-tests rewrite-tests; do
    clang -O1 "$suite.c" -o "$output/$suite"
    "$output/$suite"
  done
)
```

| Check | Coverage |
| --- | --- |
| [tests.c](../tests.c) | Autocorrect, shorthand and dictionary lookups |
| [style-tests.c](../style-tests.c) | Style rules, custom modes, duplicate Enter and cancellation |
| [rewrite-tests.c](../rewrite-tests.c) | Reference replies, saved rules, retries and holding incomplete rewrites |
| [Desktop model tests](../BUILD.md#tests) | `--ai-test` exercises the bundled model with synthetic messages |
| [Mac integration checks](../mac-tests/README.md) | Local native and Electron fields |
| [Android test app](../Android/README.md#test) | Send actions, focus changes, rewrite-only fields and password mode |

The first three suites use deterministic inputs. Run the model and platform checks for changes that affect generation, focus or sending. Passing local field tests does not establish compatibility with a live chat service.

## Release archive

For authenticated checksums, [verify your download](../SECURITY.md#verify-a-download) against the signed catalog. The [changelog](../CHANGELOG.md) links each archived release to its downloads and SHA-256 list. Where source survives, it also links the tagged tree and packaged source. GitHub’s automatic source ZIP contains a snapshot of the Git tree and can differ from the uploaded source package.

To verify a downloaded file, compare the digest with the matching filename in the [6.0 checksum list](../releases/v6.0.0/SHA256.txt). Run the command from the download folder.

**macOS**

```sh
shasum -a 256 AKA-6.0-Mac.zip
```

**Windows PowerShell**

```powershell
Get-FileHash .\AKA-6.0-Windows.zip -Algorithm SHA256
```

For the APK, substitute `AKA-6.0-Android.apk` as the filename. If the digest differs, discard the download and get a fresh copy from the matching release.
