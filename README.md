# EDC Autocorrect 2

EDC fills in missing letters after you type a space, punctuation, Tab or Return. With the default E, D and C layout, try typing the following line, then a space.

    hllo ik ix fr ngl lowky noap

You should see

    hello idk idc fr ngl lowkey nocap

An immediate Backspace after a correction followed by a space or punctuation restores what you typed and removes the separator. Return and Tab can submit or move focus, so undo is disabled for them.

## macOS 13 or later

Unzip and move EDC Autocorrect.app to Applications before opening it. Use the EDC menu bar item to manage it. In System Settings → Privacy & Security → Accessibility, allow EDC Autocorrect to make corrections. If the menu still says EDC ! after you grant permission, quit and reopen the app. Control–Option–P toggles pause. Rules are stored in ~/Library/Application Support/EDC Autocorrect/.

Mac 2.1 sends physical key codes for the active keyboard layout along with Unicode characters, including the Backspace character. For a quick check, choose EDC → Test Typing and type ik ix hllo followed by a space. Expect idk idc hello. If characters disappear or repeat in a particular editor, toggle EDC → Compatibility Mode and try again. This changes how replacement keys reach apps and remembers your preference. EDC never sends a message on its own.

If the menu shows EDC ! after updating, check that the current copy is authorized. Remove the old entry from Accessibility, add the new app and enable it. Quit and reopen EDC after changing permissions. Secure input and apps that reject synthetic typing are outside the scope of system-wide correction.

The universal build includes Apple silicon and Intel code. It is locally signed and has no Apple notarization.

## Windows 10 or 11, x64

Exit the previous version from its tray menu. Save the new executable in a writable folder. Copy over your settings.txt and custom.txt if you want to reuse them. The program creates missing files at first launch. Right-click the tray icon to manage it. Ctrl+Alt+P toggles pause. Check Start with Windows in the new app if you want the new path to launch at login. The executable is unsigned.

## Rules and shortcuts

Pause before editing settings. Save as plain text, then choose Reload Settings and Custom Words. Changes are applied together, so a bad reload leaves your current rules in use.

- In settings.txt, missing=edc selects which letters cannot be typed. Changing this set disables the 68 EDC-specific shortcuts. An empty value leaves only custom rules and exact chat protections.
- ratio=5 keeps a valid word unless the dictionary guess is at least five times as frequent. Higher values preserve more real words.
- slang=1 protects chat terms. Set slang=0 for just the frequency dictionary and your own rules.
- Custom rules take priority. Use up to 4,096 ASCII rules, one per line. Keys can contain letters, digits and apostrophes, up to 63 characters. Replacements may contain spaces, up to 157 characters. The last matching rule wins.

For example, put ik=ik in custom.txt if you want to keep ik. Use an=an to stop an from becoming and. A full list of the protected words and shortcuts is in slang.h.

The letter i alone could mean i, did or idc, so EDC leaves it alone. Use ix for idc and ik for idk. Other ambiguous words can also produce incorrect guesses. This app is intended for English typing. Mixed-case identifiers and text following @, #, / or _ are generally skipped until whitespace.

EDC processes typing locally, holds the current token and immediate undo state in memory, and saves no typing history. Use pause for sensitive input, terminals, games and editors with their own autocorrection. Some custom password fields cannot be identified and some applications ignore simulated input.

## Build and test

This is a native reimplementation using the 100,000 words and frequencies from the supplied Windows executable. The generated dictionary.h is included. To regenerate it, run python3 dictionary.py followed by the path to the original file. The script verifies the original file hash first.

From this directory, use the following commands with the macOS command line tools, Python 3 and Zig 0.13.0. Set ZIG to the full path of the Zig executable if it is outside PATH.

    sh macbuild.sh build
    sh winbuild.sh EDC-Autocorrect.exe
    clang -O2 tests.c -o test-engine && ./test-engine

The macOS build script signs the app locally and runs its offline event tests. Both binaries also take --self-test. This mode never activates system-wide autocorrection.

For Windows control tests, compile and run the following in a disposable test directory with the source files. The tests use hidden edit controls and redirect input delivery into the test process.

    zig cc -target x86_64-windows-gnu -O2 -municode tests.c -o tests.exe -luser32 -lshell32 -ladvapi32
    tests.exe

The icon files are included. To redraw them on macOS, create EDC.iconset, compile icon.m with clang -fobjc-arc -framework Cocoa, run the resulting program, then run iconutil -c icns EDC.iconset and python3 icons.py.
