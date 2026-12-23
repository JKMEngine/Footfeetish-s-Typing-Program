# Footfeetish's Typing Program

A typing trainer for Windows, written in C++. It finds your weakest keys and trains them.

## Pages

- **type**: timed rounds of 15, 30, 60 or 120 seconds.
  - *words*: common words, with optional punctuation and numbers
  - *weak keys*: real words that contain your 6 weakest keys
  - *key drill*: short patterns on your 3 weakest keys, or on a key you select in stats
- **lessons**: 12 steps from the home row to numbers
- **stats**: weakest and strongest keys, keyboard strength map, speed history
- **settings**: stop on mistake, show keyboard, reset stats

Shortcuts: `Tab` restarts, arrow keys move between options, `Enter` selects.

A key is ranked after 5 presses, by recent speed × accuracy³. A US QWERTY layout is assumed.
Progress is saved in `%APPDATA%\TypeTrainer\profile.txt`.

## Build

Install Visual Studio with "Desktop development with C++", then choose *File > Open > Folder*,
open this folder, select `TypeTrainer.exe` as the startup item and press F5.

Or from a terminal with CMake:

    cmake -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release

GitHub also builds every push: open the *Actions* tab, pick the latest run and download `TypeTrainer`.

## Where to change things

| To change | Edit |
|---|---|
| Colors, font sizes, spacing | `src/theme.h` |
| Page layout and wording | `src/screens.h` |
| Button and icon looks | `src/canvas.h` |
| What a click or key does, modes, saving | `src/app.h` |
| Key scoring, text generation, lessons | `src/core.h` |
| Word lists | `src/words.h` |
| Window, input, timers | `src/main.cpp` |
| Tests for `core.h` | `tests/test_core.cpp` |

Word list credits are in `THIRD_PARTY.txt`.
