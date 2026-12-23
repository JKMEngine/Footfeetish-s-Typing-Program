# Footfeetish's Typing Program

A typing trainer for Windows. It finds your weakest keys and helps you train them.

## Run it

1. On the GitHub page, click the green **Code** button, then **Download ZIP**.
2. Right-click the downloaded file and choose **Extract All**.
3. Open the folder and double-click **TypeTrainer.exe**.

If Windows shows a blue warning, click **More info**, then **Run anyway**.
It appears because the program is not signed by a registered company.

## Use it

| Page | What it does |
|---|---|
| type → words | Timed typing test |
| type → weak keys | Words that contain your 6 weakest keys |
| type → key drill | Short patterns for your 3 weakest keys |
| lessons | Learn the keyboard in 12 steps |
| stats | See your weakest and strongest keys. Click a key to drill it |
| settings | Turn the keyboard picture or "stop on mistake" on or off |

Turn on **complex words** for long, difficult words such as *acquiescence*.

`Tab` restarts. The arrow keys and `Enter` work instead of the mouse.

## Change the code

New to this? Follow **[BEGINNER_GUIDE.md](BEGINNER_GUIDE.md)**. It starts with a two-minute change.

## Files

| File | What is inside |
|---|---|
| `TypeTrainer.exe` | The finished program |
| `src/theme.h` | Colors and sizes. **Start here** |
| `src/lessons.h` | The lessons, and what you need for each star |
| `src/words.h`, `src/complex_words.h` | The word lists |
| `src/screens.h` | What each page looks like |
| `src/app.h` | What happens when you click or type |
| `src/keys.h` | How weak and strong keys are measured |
| `src/profile.h` | Your saved progress and settings |
| `src/text_generator.h` | Makes the text you type |
| `src/typing_round.h` | Checks your typing, speed and accuracy |
| `src/canvas.h` | Tools for drawing text, boxes, icons and buttons |
| `src/main.cpp` | Opens the window. The program starts here |
| `tests/` | Automatic checks |
| `CMakeLists.txt`, `.github/`, `src/app.rc`, `src/app.manifest` | Build instructions for the computer |

Your progress is saved on your PC in `%APPDATA%\TypeTrainer\profile.txt`.
The program expects a US QWERTY keyboard.
