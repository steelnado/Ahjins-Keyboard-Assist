<p align="center"><img src="docs/AKA-Logo.png" width="112" alt="AKA keyboard logo"></p>
<h1 align="center">AKA · Ahjin’s Keyboard Assist</h1>
<p align="center">Offline autocorrect and message rewriting for Android, macOS and Windows</p>

[Downloads](#downloads) · [Quick start](#quick-start) · [Writing modes](docs/MODES.md) · [Changelog](CHANGELOG.md) · [Source code](#source-code) · [Troubleshooting](#troubleshooting) · [Privacy](#privacy) · [Security](SECURITY.md)

In **Normal** mode, AKA restores missing letters as you type. With the default E, D and C settings, `ik` becomes `idk`, `ix` becomes `idc` and `idk` stays short. Choose a **writing mode** to rewrite a whole message in one of 28 styles or a voice you create.

| Type `hi how are u` | Built-in response |
| --- | --- |
| Casual / Gen Z | yoo wsp how u been? |
| Formal English | Greetings. How have you been? |
| Polite English | Hello! May I ask how you are doing? |
| Ancient English | Hail, friend! How farest thou? |
| Shakespearean English | Good morrow, dear companion! How fares thy spirit? |

[Compare all 28 styles](docs/MODES.md#style-comparison) · [Save your own replies](docs/MODES.md#saved-sentences) · [Create a custom mode](docs/MODES.md#custom-modes)

## Downloads

**[AKA 6.0](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/tag/v6.0.0)** includes the local model in each app download. Download directly from this project and [verify the file before opening it](SECURITY.md#verify-a-download).

| Platform | Download | Installation |
| --- | --- | --- |
| Android 9+ · ARM64 | [APK · 237 MB](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Android-public.apk) | Allow about 750 MB of free space. Install the APK, open AKA Keyboard, then tap **Enable AKA** and **Choose AKA**. |
| macOS 13+ · Apple silicon and Intel | [Mac ZIP · 222 MB](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Mac-public.zip) | Move `AKA.app` to Applications. Allow the app in **System Settings → Privacy & Security → Accessibility**. |
| Windows · x64 | [Windows ZIP · 224 MB](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Windows.zip) | Extract the whole ZIP to a writable folder. Run `AKA.exe` alongside `AKA.gguf` and the DLLs. |

The Mac and Android files marked `-public` remove local build paths. They use the same 6.0 app version as the originals. The setup guide uses the original filenames.

Quit older desktop copies before upgrading. The Mac app is locally signed without notarization. The Windows executable is unsigned. The Android APK is locally signed and distributed outside Google Play.

[Setup and migration guide](AKA-Quick-Start.txt) · [Public rebuild checksums](releases/v6.0.0/PUBLIC-SHA256.txt) · [Original checksums](releases/v6.0.0/SHA256.txt) · [All releases](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases)

## Quick start

1. **Preview privately.** On desktop, open **Preview a Rewrite** from the Mac menu bar or Windows tray. On Android, open the AKA app. Try `hi how are u`, then try a message of your own. Preview never sends.
2. **Choose a mode.** Use **Writing Mode** on desktop or **Use on keyboard** on Android. Choose **Normal** to return to autocorrect.
3. **Type in an empty chat box.** Keep the message on one line with the cursor at the end. Several sentences are fine.
4. **Press Enter once** on desktop or tap **AI send** on Android. Keep the same chat focused while AKA finishes. If the Android key says **Rewrite**, review the result and use the chat app’s Send button.

> [!WARNING]
> Auto-send can deliver a rewrite immediately, and AI can change the meaning. Press **Escape** on desktop or tap **Cancel** on Android while a send is pending. Once delivery starts, cancellation cannot recall a message. Preview important drafts first.

## Changelog

| Release | What changed |
| --- | --- |
| [AKA 6.0](releases/v6.0.0/) | Saved sentences per style, guided retries and checks for each sentence before sending the complete rewrite. |
| [AKS Keyboard 1.0](releases/android-v1.0.0/) | First Android keyboard with local preview, custom tone and automatic sending in compatible fields. |
| [AKS 5.1](releases/v5.1.0/) | One Enter queues the desktop message until the model finishes, even when it takes longer than half a second. |

**[Read the full changelog](CHANGELOG.md)** for all ten archived releases, starting with the original Windows EDC Autocorrect executable.

## Source code

[Browse main](https://github.com/steelnado/Ahjins-Keyboard-Assist/tree/main) · [Download the 6.0 source ZIP · 8.3 MB](https://github.com/steelnado/Ahjins-Keyboard-Assist/releases/download/v6.0.0/AKA-6.0-Source.zip) · [Explore the source and run tests](docs/SOURCE.md)

| Area | Start here |
| --- | --- |
| Desktop apps | [macOS](mac.m) · [Windows](app.c) · [Build instructions](BUILD.md) |
| Android keyboard | [Keyboard](Android/src/Keyboard.java) · [Preview and setup](Android/src/Home.java) · [Build instructions](Android/README.md) |
| Autocorrect | [Correction engine](engine.h) · [Chat shorthand](slang.h) · [Android shortcuts](Android/src/Words.java) |
| Writing modes | [Style definitions](styles.h) · [Examples and saved replies](examples.h) · [Rewrite checks](ai-text.h) |

## Troubleshooting

| What you see | What to do |
| --- | --- |
| **AI / Rewriting** or **Queued** | The first run can take several seconds. If you already pressed Enter, leave the field focused and wait. |
| **Held** | Preview the same message. Simplify the sentence that failed or [save a preferred rewrite](docs/MODES.md#saved-sentences). A tracked draft stays unsent if any sentence fails. |
| **Esc** | Tracking stopped. Press Escape, clear the field and type again from an empty box. |
| **AKA !** on Mac | Check Accessibility access for the copy you are running. |
| A chat app ignores the rewrite | Test Preview first. Try a short, typed line without emoji, pasted text or selections. Some apps reject simulated input or hide drafts. Live Discord delivery is unverified. |
| All your letter keys work | On desktop, set `missing=` in `settings.txt` and reload settings. Backspace immediately undoes a correction. |

**Pause on desktop** with Control–Option–P on Mac or Ctrl+Alt+P on Windows. On Android, hold Space to switch keyboards. Desktop tracking cannot read back the field. An untracked message or slash command can pass through unchanged when you press Enter.

## Privacy

The apps process drafts on your device. No API key or network connection is required to write. The Android keyboard requests no Internet permission. Saved sentences are stored locally in plain text. Avoid saving sensitive details, and pause or switch keyboards for passwords and private fields.

## Trust and verification

- [Inspect how a message is processed](docs/SOURCE.md#how-a-message-is-rewritten) and [run the local tests](docs/SOURCE.md#tests).
- [Check the signed release catalog](SECURITY.md#verify-a-download). It covers the archived downloads and the two public rebuilds. The catalog was signed after the original releases.
- [Report a security problem privately](SECURITY.md#report-a-security-problem). Keep personal messages, keys and passwords out of public issues.

## Feedback and notices

[Report a problem or request a feature](https://github.com/steelnado/Ahjins-Keyboard-Assist/issues/new). Include your platform, AKA version, app, writing mode and a made-up example that reproduces the issue. Mention whether it also happens in Preview. Leave out private chats, credentials and signing keys.

[AKA rights notice](NOTICE.md) · [Model terms](LFM-License.txt) · [llama.cpp license](llama-license.txt) · [Word-data notices](Word-data.txt)
