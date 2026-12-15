# Ahjin’s Keyboard Assist 6.0

The application is native C and Objective-C. Both platforms use the same local
model, prompt builder, draft state and cancellation checks. Read AKA-Quick-Start.txt
for installation, privacy, usage and limitations.

## Building from this source archive

Extract AKA-Source into a writable folder and work inside AKA-Source. The scripts
expect a sibling directory called ai. Use a Mac with Xcode command line tools,
CMake, Ninja, Python 3, curl and unzip. The source archive omits the large model
and upstream runtime. The two packaged desktop releases already include them.

    sh dependencies.sh
    sh build-libraries.sh
    sh macbuild.sh ../mac-build

To cross-compile the x64 Windows release on the same Mac, install Zig 0.13.0
at ../zigarm/ziglang/zig, or set ZIG to the path of its executable.

    sh winbuild.sh ../windows-build

Only the dependency setup script downloads files. At runtime AKA uses no
network service. The pinned runtime is ggml-org/llama.cpp b13267. The model
is the unmodified LiquidAI LFM2.5-350M-QAD-Q4_0 GGUF. See the accompanying
LFM and llama.cpp notices. The English lookup data is already embedded in
english.h and dictionary.h. Its provenance and license notices are recorded
in Word-data.txt. The optional generators are not part of the build.

## Tests

Run the packaged executable with --self-test for synthetic autocorrect events
or --ai-test to load the real bundled model and exercise synthetic messages.
The model test simulates Enter before submitting each message and checks
that an accepted result can be consumed only once. Its 60-second test timeout
does not apply to the app. Neither test installs a keyboard listener. On macOS use the executable under
AKA.app/Contents/MacOS/AKA. To inspect a synthetic sample with the real model
on Apple silicon, use the style number followed by a space and a message.
Use 0 for all styles.

    sh maclink.sh arm64 ai-check.c -o ../ai/check
    echo '2 Can you send me the photos tomorrow?' | ../ai/check ../ai/low.gguf
    clang -O2 style-tests.c -o ../ai/styles && ../ai/styles
    clang -O2 tests.c -o ../ai/engine && ../ai/engine

The AKS_FIXTURE flag is confined to deterministic keyboard regression tests.
It supplies legacy outputs without model timing variance. Production uses
worker.h and ai-text.h. Normal autocorrect uses engine.h without inference.
The separate mac-tests/live-model.m integration tests exercise real model
output in a hidden Electron contenteditable field and a textarea.

## Version 6 checks
Build the portable rule and cancellation tests from this directory.

    clang -O1 -fsanitize=address,undefined rewrite-tests.c -o ../ai/check-rules
    ../ai/check-rules

The Android project is included in Android/. See Android/README.md.
The source archive omits all private signing keys and large runtime dependencies.
The historical AKS bundle and package IDs remain in use for updates.
