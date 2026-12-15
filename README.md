# Ahjin’s Keyboard Assist 4.0

See AKS-Quick-Start.txt for setup, mode definitions and limits. The native apps share engine.h, lexicon.h, styles.h, voices.h, sentence.h, syntax.h, draft.h and config.h. The frequency dictionary in dictionary.h comes from the original supplied EDC-Autocorrect.exe. The optional dictionary.py script extracts the data again if given that exact original file.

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

The distributable source includes the generated english.h. No dictionary
download or language service is required to build or run AKS. Word-data.txt
contains data attribution and licenses. The optional makelex.py generator
takes a directory containing words.txt (dwyl words_alpha.txt), license
(dwyl license), webster.txt (Gutenberg 29765 UTF-8) and wordnet.zip (NLTK
WordNet 3.0). Run it from this directory using python3 makelex.py DATA_DIR.

To inspect the output of all 30 shipped styles for an input line locally

    clang -O2 checkstyles.c -o checkstyles
    echo "I like to play games. Can u help me pls?" | ./checkstyles

The mode menu is generated from styleNames and the custom modes file.
Always use registers[mode].dialect for the original seven-column voice table.
The normal autocorrect mode never uses the full-draft rewriting pipeline.
