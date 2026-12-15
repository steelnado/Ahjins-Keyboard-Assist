<p align="center"><img src="docs/AKA-Logo.png" width="112" alt="AKA keyboard logo"></p>

# AKA · Ahjin’s Keyboard Assist

AKA restores missing letters, keeps chat shorthand short and rewrites English messages in a selected style. It runs offline on Android, macOS and Windows. All three app downloads include the local model.

## Download 6.0

| Platform | Download | Setup |
| --- | --- | --- |
| Android 9+ · ARM64 | [APK](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Android.apk) | Install the APK, then use **Enable AKA** and **Choose AKA**. |
| macOS 13+ · Apple silicon and Intel | [Mac ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Mac.zip) | Quit the older version, move AKA to Applications and grant Accessibility access. |
| Windows · x64 | [Windows ZIP](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Windows.zip) | Extract the whole folder and run `AKA.exe` beside its model and DLLs. |

[Setup guide](AKA-Quick-Start.txt) · [Checksums](releases/v6.0.0/SHA256.txt) · [Source package](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Source.zip)

The Mac app is locally signed without notarization. The Windows executable is unsigned. The Android APK is locally signed and distributed outside Google Play.

## Try a rewrite

Choose Shakespearean English and preview **hi how are u**. The built-in example gives “Good morrow, dear companion! How fares thy spirit?” Pick from 28 styles or save wording for a particular message. Normal mode keeps shortcuts such as **ik → idk** and **ix → idc**.

In a writing mode, press Enter once in a supported empty chat field. AKA waits for the entire rewrite. On desktop press Escape to cancel. On Android use Cancel. If the Android key says Rewrite, review the draft and use the other app’s Send button.

**Automatic sending can deliver text immediately.** The model can change meaning. Preview important messages and disable automatic sending where available. Use one line of plain English. Some apps do not expose editable drafts or accept synthetic typing. Live Discord delivery is unverified.

## Source and privacy

- [Desktop build and tests](BUILD.md) and [Android build and tests](Android/README.md)
- [Model terms](LFM-License.txt), [llama.cpp license](llama-license.txt) and [word-data notices](Word-data.txt)
- The apps process drafts locally. Saved sentences and preferences remain on the device. Build dependencies need a download. The packaged apps need no API key.
- Application binaries and model files are attached to releases. Android signing keys, local preferences and build caches are excluded.

## Release history

| Release | Platforms | Verification |
| --- | --- | --- |
| [AKA 6.0 · Ahjin’s Keyboard Assist](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v6.0.0) | Android, Windows, macOS | [Checksums](releases/v6.0.0/SHA256.txt) |
| [AKS Keyboard 1.0 for Android](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/android-v1.0.0) | Android | [Checksums](releases/android-v1.0.0/SHA256.txt) |
| [AKS 5.1](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v5.1.0) | Windows, macOS | [Checksums](releases/v5.1.0/SHA256.txt) |
| [AKS 5.0](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v5.0.0) | Windows, macOS | [Checksums](releases/v5.0.0/SHA256.txt) |
| [AKS 4.0.1](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v4.0.1) | macOS | [Checksums](releases/v4.0.1/SHA256.txt) |
| [AKS 4.0](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v4.0.0) | Windows, macOS | [Checksums](releases/v4.0.0/SHA256.txt) |
| [AKS 3.0](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v3.0.0) | Windows, macOS | [Checksums](releases/v3.0.0/SHA256.txt) |
| [EDC Autocorrect 2.1](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v2.1.0) | Windows, macOS | [Checksums](releases/v2.1.0/SHA256.txt) |
| [EDC Autocorrect 2.0](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v2.0.0) | Windows, macOS | [Checksums](releases/v2.0.0/SHA256.txt) |
| [EDC Autocorrect · Original Windows build](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/edc-original) | Windows | [Checksums](releases/edc-original/SHA256.txt) |

The Git history reconstructs preserved releases in order. The earliest Windows build was unversioned and has no surviving source here. The 2.1 Windows executable and source package have different resource versions. The 4.0.1 source ZIP was assembled from the preserved macOS patch. Android 1.0 used a separate version sequence.
