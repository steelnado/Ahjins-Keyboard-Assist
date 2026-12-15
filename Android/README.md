# AKA Android 6.0
A native Android IME, local preview activity and on-device C inference bridge.
The keyboard uses Android InputConnection. It snapshots a single draft on Enter
and checks the active input session, text, selection and final edit before
requesting IME_ACTION_SEND. No overlay, Accessibility service or network is used.
The model is LiquidAI LFM2.5 350M QAD Q4_0 with llama.cpp b13267.
The APK contains the unmodified model and the notices in assets.

## Rebuild on macOS
From this directory, with Android platform 35, build tools 35.0.0, NDK r28c,
CMake 4.4, Ninja, a JDK with javac and keytool, curl, tar and zip available,
run the following. Use absolute paths for the SDK and key. The source package
does not include the original local signing key. Use your own key for local
builds and keep the same key for future updates. A separate signing key
requires uninstalling any previous version signed with a different key.

    export SDK="$ANDROID_HOME/platforms/android-35"
    export BT="$ANDROID_HOME/build-tools/35.0.0"
    export NDK="$ANDROID_HOME/ndk/28.2.13676358"
    export AKS_KEYSTORE="$HOME/aks-local.p12"
    export AKS_PASS    # set to a private keystore password before building
    sh dependencies.sh
    sh native.sh
    sh build.sh

The output is build/AKS.apk. Rename this to AKA-6.0-Android.apk for distribution. Dependencies download into a sibling ai folder
and checksums are verified. The package uses Android API 28+, arm64-v8a.
Model and runtime components are bundled for offline usage.

## Test
Use the app's test input, or compile the separate offline test app in probe
with platform 35. The test app never transmits input. Its first field reports
the count and content of Send actions. The second only accepts edits. The
third is a password field. With Shakespearean selected, place the cursor at
the end of the first field, tap AI send, and switch to the second field while
the request is pending. Both drafts should remain unchanged. Tap Rewrite in
the second field and check that the first-person message is rewritten without
a Send. Return to the first field and double-tap AI send. Check for one Send.
Check that password mode disables shortcuts and the AI selector.
