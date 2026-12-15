Run these checks in this directory on macOS. They use fixed synthetic input and local fields only. Electron routes both output paths to its own renderer without passing through the system event tap. The checks do not interact with Discord or require access to other apps.

    clang -mmacosx-version-min=13.0 -fobjc-arc -O2 -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices native.m -o native
    ./native

The Electron test uses Electron 37.10.3, Node headers and N-API 8. Adjust the header path if needed.

    clang -bundle -undefined dynamic_lookup -O2 -fobjc-arc -mmacosx-version-min=13.0 -DNAPI_VERSION=8 -I/usr/local/include/node -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices harness.m -o harness.node
    electron test.js
