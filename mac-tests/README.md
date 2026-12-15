Run these checks in this directory on macOS. They use fixed synthetic input and local fields only. Electron routes test output to its own renderer without passing through the system event tap. The checks do not interact with Discord or require access to other apps.

    clang -mmacosx-version-min=13.0 -fobjc-arc -O2 -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices native.m -o native
    ./native

The Electron test uses Electron 37.10.3, Node headers and N-API 8. Adjust the header path if needed.

    clang -bundle -undefined dynamic_lookup -O2 -fobjc-arc -mmacosx-version-min=13.0 -DNAPI_VERSION=8 -I/usr/local/include/node -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices harness.m -o harness.node
    electron test.js

For the real model test on Apple silicon, use the following from the source root after building the libraries. This test simulates one Enter before generation and verifies one delivery of the completed rewrite in each hidden field. The separate --ai-test checks cancellation and late results.

    sh maclink.sh arm64 -bundle -undefined dynamic_lookup -fobjc-arc -DNAPI_VERSION=8 -I/usr/local/include/node -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices mac-tests/live-model.m -o mac-tests/harness.node
    AKS_TEST_MODEL="$PWD/../ai/low.gguf" electron mac-tests/live-model.js
