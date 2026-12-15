# Changelog

[Project home](README.md) · [Install AKA](README.md#downloads) · [Source guide](docs/SOURCE.md)

This archive follows the project from EDC Autocorrect through AKS to AKA. The Git commits reconstruct preserved releases. The order below reflects that history, newest first. Each release page includes the original downloads available for that version.

## AKA 6.0

**Android, Windows, macOS** · `v6.0.0`

- Rebuilt the Mac and Android packages for public distribution with local development paths removed. [Additional checksums](releases/v6.0.0/PUBLIC-SHA256.txt) cover the two new downloads.
- Unified the three apps under the **AKA** name and keyboard logo.
- Added [saved sentences](docs/MODES.md#saved-sentences) so the same input can have different preferred replies in each style.
- Added examples to guide retries. AKA checks each sentence and waits for the entire tracked message before submitting it. If a sentence still fails, the draft stays unsent.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v6.0.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v6.0.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Source.zip) · [SHA-256](releases/v6.0.0/SHA256.txt)

## AKS Keyboard 1.0 for Android

**Android** · `android-v1.0.0`

- Introduced the Android keyboard and an on-device preview with 28 styles and a custom tone.
- Added automatic sending in compatible fields and a review step for fields that only allow rewriting.

Android started its own version sequence here. The tag also contains the existing desktop 5.1 code.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/android-v1.0.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/android-v1.0.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/android-v1.0.0/AKS-Android-Source.zip) · [SHA-256](releases/android-v1.0.0/SHA256.txt)

## AKS 5.1

**Windows, macOS** · `v5.1.0`

- Removed the half-second deadline. Pressing Enter once now queues the message until the local model finishes.
- Added cancellation for pending sends when you press Escape, edit the draft or switch fields.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v5.1.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v5.1.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v5.1.0/AKS-5.1-Source.zip) · [SHA-256](releases/v5.1.0/SHA256.txt)

## AKS 5.0

**Windows, macOS** · `v5.0.0`

- Introduced offline AI rewriting with the bundled, quantized LiquidAI LFM2.5 model.
- Held results that missed the half-second deadline. Version 5.1 changed this behavior.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v5.0.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v5.0.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v5.0.0/AKS-5-Source.zip) · [SHA-256](releases/v5.0.0/SHA256.txt)

## AKS 4.0.1

**macOS** · `v4.0.1`

- Improved macOS Accessibility permission checks and recovery when the keyboard listener stops.

The source ZIP combines the preserved 4.0 files with the Mac patch. Windows code remained at 4.0.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v4.0.1) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v4.0.1) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v4.0.1/AKS-4.0.1-Source.zip) · [SHA-256](releases/v4.0.1/SHA256.txt)

## AKS 4.0

**Windows, macOS** · `v4.0.0`

- Expanded the selection of writing modes, sentence transformations and English word data.
- Included the setup guide and word-data notices with the release.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v4.0.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v4.0.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v4.0.0/AKS-Source.zip) · [SHA-256](releases/v4.0.0/SHA256.txt)

## AKS 3.0

**Windows, macOS** · `v3.0.0`

- Introduced the Ahjin’s Keyboard Assist name, originally abbreviated **AKS**.
- Added selectable writing modes and custom styles. Pressing Enter triggered a rewrite after a one-second delay.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v3.0.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v3.0.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v3.0.0/AKS-Source.zip) · [SHA-256](releases/v3.0.0/SHA256.txt)

## EDC Autocorrect 2.1

**Windows, macOS** · `v2.1.0`

- Added a macOS compatibility mode and typing tests for editors that handle replacements differently.

The Windows executable reports 2.1. The archived source still declares Windows resource version 2.0, so an exact match is unconfirmed.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v2.1.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v2.1.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v2.1.0/EDC-Autocorrect-Source.zip) · [SHA-256](releases/v2.1.0/SHA256.txt)

## EDC Autocorrect 2.0

**Windows, macOS** · `v2.0.0`

- Added missing-letter corrections, chat shorthand, custom word rules and immediate undo.
- Included native apps for the macOS menu bar and Windows tray.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v2.0.0) · [Browse source](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/v2.0.0) · [Source ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v2.0.0/EDC-Autocorrect-Source.zip) · [SHA-256](releases/v2.0.0/SHA256.txt)

## EDC Autocorrect for Windows

**Windows** · `edc-original`

The first preserved Windows executable has no confirmed version number. Only the executable and checksum survive in this archive. The tag records those files and has no application source.

[Downloads](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/edc-original) · [SHA-256](releases/edc-original/SHA256.txt)
