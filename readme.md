# THE ESCAPE PROTOCOL – A Logic Puzzle Adventure Game in C






An interactive, menu-driven console adventure game written in pure **ISO C99** with zero external dependencies. Trapped inside the locked-down **Sector-7 Underground Research Facility**, you must clear five sequential security rooms before your lives or the facility lockdown timer run out.



## Features

- **5 Sequential Security Rooms** (no skipping allowed; Rooms 1–4 unlock clue fragments needed for Room 5):
  1. **Room 1 – Security Code:** Crack a randomly generated numerical lock using even/odd and higher/lower feedback.
  2. **Room 2 – The Cipher:** Decode Caesar-shifted security codewords with difficulty-scaled shifts.
  3. **Room 3 – Memory Lock:** Memorize and reproduce progressively longer random digit sequences.
  4. **Room 4 – The Laser Grid:** Navigate a randomized 2D grid (`W/A/S/D`) from `P` to `E` while avoiding walls (`#`) and lasers (`X`), with guaranteed solvability and BFS-powered hints.
  5. **Room 5 – Master Password:** Combine all four clue fragments (`[R2]-[R1][R3]-[R4]`) to open the Main Blast Door and escape.
- **3 Difficulty Modes:** Easy, Medium, and Hard scale lives, hints, score penalties, lockdown timer, code range, cipher shift, memory rounds, and grid size.
- **Live Terminal HUD:** Dark facility aesthetic with ANSI colors, progress bar, live lockdown countdown, score, lives, and hints remaining.
- **Persistent Leaderboard:** Saves and sorts the Top 10 high scores in `highscores.txt` using standard C file handling.
- **Crash-Safe Input Validation:** Line-based `fgets()` and `strtol()` parsing prevents invalid input from crashing or looping the console.

## Repository Structure

```text
the-escape-protocol-c/
├── escape_protocol.c    # Complete C99 source code
├── preview.png          # Game terminal preview image
├── README.md            # Project documentation
└── .gitignore           # Excludes compiled binaries and local highscores.txt
```

## How to Compile and Run

### Windows (VS Code / PowerShell / Command Prompt with GCC)

```bash
gcc -std=c99 -Wall -Wextra escape_protocol.c -o escape_protocol.exe
.\escape_protocol.exe
```

### Linux / macOS

```bash
gcc -std=c99 -Wall -Wextra escape_protocol.c -o escape_protocol
./escape_protocol
```

### Code::Blocks (Windows)

1. Create a new **Console Application (C)** project.
2. Replace `main.c` with `escape_protocol.c`.
3. Enable C99 under **Settings → Compiler → Compiler flags → `-std=c99`**.
4. Press **F9** to build and run.

*Note:* If your console does not support ANSI escape colors, set `#define USE_COLORS 0` near the top of `escape_protocol.c` and recompile.

## C Programming Concepts Used

| Concept | Implementation in Project |
| :--- | :--- |
| **Structures (`struct`)** | `DifficultyConfig`, `Clues`, `Player`, `HighScore` |
| **Pointers** | Passing `Player *`, `const DifficultyConfig *`, and `Clues *` to room functions |
| **1D & 2D Arrays** | Digit sequences, cipher word pools, `grid[MAX_GRID][MAX_GRID]`, BFS distance matrix |
| **Strings** | `strlen`, `strcpy`, `strncpy`, `strcmp`, `snprintf`, `toupper`, Caesar encryption |
| **Control Flow & Loops** | `if/else`, `switch`, `for`, `while`, `do-while`, and nested loops |
| **Randomization** | `srand((unsigned int)time(NULL))` and `rand()` for replayable puzzles |
| **File Handling** | `fopen`, `fscanf`, `fprintf`, `fclose` for persistent `highscores.txt` |
| **Algorithms** | Monotone safe-path generation, Breadth-First Search (BFS) hint solver, Bubble Sort |

## License

This project was developed for educational purposes and is free to use under the MIT License.
