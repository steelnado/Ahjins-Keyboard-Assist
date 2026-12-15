# Ahjin’s Keyboard Assist 3.0

See AKS-Quick-Start.txt for setup, mode definitions and limits. The native apps share engine.h, styles.h, draft.h and config.h. The frequency dictionary in dictionary.h comes from the original supplied EDC-Autocorrect.exe. The optional dictionary.py script extracts the data again if given that exact original file.

From this directory with the macOS command line tools, Python 3 and Zig 0.13.0 on PATH, run

    sh macbuild.sh build
    sh winbuild.sh AKS.exe

The Mac build script signs the app locally and runs the offline test. Both executables support --self-test without a global keyboard listener.

Run the portable regression suite and the style tests separately

    clang -O2 tests.c -o test-engine && ./test-engine
    clang -O2 style-tests.c -o test-styles && ./test-styles

For Windows control tests, compile the following and run tests.exe in a scratch directory on Windows or under CrossOver. It redirects output to hidden controls and checks the timer, selection and cancellation without contacting other apps.

    zig cc -target x86_64-windows-gnu -O2 -municode tests.c -o tests.exe -luser32 -lshell32 -ladvapi32 -lgdi32

The mac-tests directory contains native and Electron test harnesses. The icon files are included. To regenerate them, create AKS.iconset, compile icon.m with clang -fobjc-arc -framework Cocoa, run it and then use iconutil -c icns AKS.iconset and python3 icons.py.
