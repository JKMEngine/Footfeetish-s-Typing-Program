# Beginner guide

## The one thing to know first

You edit **source code** (the files in `src`). A program called a **compiler** turns it into
`TypeTrainer.exe`. So changing the code does nothing to the `.exe` until it is **built** again.
GitHub builds it for you after every change.

## Your first change: a new background color

1. On GitHub, open `src/theme.h`.
2. Click the **pencil** icon at the top right of the file.
3. Find this line:

   ```cpp
   constexpr ARGB bg     = rgb(0x2E1A47);   // window background
   ```

4. Change `2E1A47` to `10243A`, which is dark blue. Keep the `0x` in front.
   To find other colors, search the web for "color picker" and copy the 6 characters after `#`.
5. Click **Commit changes**, then **Commit changes** again. A *commit* is a saved change.

## Get your new .exe

1. Click the **Actions** tab at the top of the GitHub page.
2. Click the newest line in the list. Wait until it has a green check mark, usually a few minutes.
3. Scroll down to **Artifacts** and click **TypeTrainer** to download it.
4. Extract the zip and run `TypeTrainer.exe`.

The `TypeTrainer.exe` in the main folder is the original version. It does not change by itself.
To replace it, click **Add file → Upload files** on the main page and drop your new `.exe` there.

**Red cross instead of a green check?** The code has a mistake. Click the red step to see the line
number. Often it is a missing `;` or `"`. To undo a change, open the file, click **History**, and
copy the old version back.

## More changes to try

| I want to... | File | What to do |
|---|---|---|
| Add a word | `src/complex_words.h` | Add `"myword",` to the list |
| Make the practice text bigger | `src/theme.h` | Change `fontTyping = 28` to `30` |
| Make 3 stars easier | `src/lessons.h` | Lower `0.97` or `30` in `starsFor` |
| Train more weak keys at once | `src/app.h` | Change `weakestKeys(6)` to `weakestKeys(8)` |
| Make mistakes count more | `src/keys.h` | Add another `* accuracy` in `score()` |

Change one thing at a time, so you know what caused a problem.

## Reading the code

| You see | It means |
|---|---|
| `// text` | A comment for people. The computer ignores it |
| `int count = 0;` | A variable named `count` that holds a whole number |
| `double` | A number with decimals |
| `bool` | `true` or `false` |
| `char` | One character, such as `'a'` |
| `std::string` | Text |
| `std::vector<int>` | A list of whole numbers that can grow |
| `const` | This value will not change |
| `if (a == b)` | Compares. One `=` sets a value, two `==` compare |
| `&&`, `\|\|`, `!` | and, or, not |
| `count++` | Add 1 to `count` |
| `void name()` | A function (a named set of steps) that gives nothing back |
| `struct` / `class` | A group of variables and functions that belong together |
| `#include "keys.h"` | Use the code from that file here |
| `a ? b : c` | If `a` is true use `b`, otherwise use `c` |

## Follow one key press through the program

1. `src/main.cpp`: Windows reports the key, and `windowProc` receives it.
2. `src/app.h`: `typeCharacter` passes it to the current round.
3. `src/typing_round.h`: `type` checks if it is correct.
4. `src/keys.h`: `addPress` updates the statistics of that key.
5. `src/screens.h`: `drawTyping` shows the result.

A good reading order is `theme.h`, `lessons.h`, `keys.h`, `typing_round.h`, then `app.h`.
Leave `canvas.h` and `main.cpp` for last, because they are the hardest.

## Build on your own PC (optional)

1. Install [Visual Studio Community](https://visualstudio.microsoft.com/vs/community/), which is free.
   Tick **Desktop development with C++** during the installation.
2. Choose **Open a local folder** and pick this folder.
3. Wait for it to finish loading, select `TypeTrainer.exe` next to the green arrow, and press **F5**.
