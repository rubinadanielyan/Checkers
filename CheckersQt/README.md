# Checkers | C++ and Qt

The opening screen and Qt window use the same C++ logo, inspired by the photographed wooden board and engraved checkers.

A local two-player 8 × 8 game with forward steps, captures in both directions, and long-diagonal kings, with a full 24-piece game against the bot and a separate short bot challenge. Both bot modes are untimed and do not affect the local match score. The bot selects the first legal move from a stable ordering; it is not an advanced opponent. Captures remain mandatory; choose any legal capture. Continue with the same piece when a second capture is available. Reaching the far row crowns the piece and ends that turn. This is a project ruleset, not a claim of all rules from any tournament variant.

## Run from the VS Code PowerShell terminal

Extract the ZIP and open the **CheckersQt** folder in VS Code. Open **Terminal → New Terminal**. Run these commands from the folder containing `CMakeLists.txt`. The paths match **Qt 6.12.1 MinGW 64-bit** installed under `C:\Qt`. If your permitted Qt installation is in a different place, adjust the three tool locations.

```powershell
$env:Path = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\Ninja;C:\Qt\Tools\CMake_64\bin;" + $env:Path

cmake -S . -B build-vscode -G Ninja -DCMAKE_BUILD_TYPE=Release "-DQt6_ROOT=C:/Qt/6.12.1/mingw_64" "-DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1510_64/bin/g++.exe"
if ($LASTEXITCODE -eq 0) { cmake --build build-vscode }
if ($LASTEXITCODE -eq 0) { .\build-vscode\bin\checkers_qt.exe }
```

**Windows security:** These commands do not change any Windows security settings. If Windows Application Control blocks MinGW's `collect2.exe` or either game executable, the build or launch cannot proceed with that blocked setup. VS Code does not change that policy. Use a Qt/C++ development machine where the compiler and local binaries are permitted. Do not disable protections for this project.

On Linux with Qt 6 Widgets development files:

```sh
cmake -S . -B build -DQt6_ROOT=/path/to/Qt/6.8.3/gcc_64
cmake --build build
ctest --test-dir build --output-on-failure
./build/bin/checkers_qt
```

## Independent C++ backend demo

Qt and the backend are separate executables. The Qt interface starts `checkers_backend` in a separate process, sends a command and reads its answer. It does not decide legal moves, the bot response, scores or the save format.

To build and test the backend without installing Qt, use a working C++17 toolchain:

```sh
cmake -S . -B backend-build -DCHECKERS_QT=OFF
cmake --build backend-build
ctest --test-dir backend-build --output-on-failure
./backend-build/bin/checkers_backend bot-full
./backend-build/bin/checkers_backend move bot c3 d4
./backend-build/bin/checkers_backend bot-step

# Optional short challenge
./backend-build/bin/checkers_backend bot-new
./backend-build/bin/checkers_backend move bot c3 e5
./backend-build/bin/checkers_backend state bot
./backend-build/bin/checkers_backend move bot e5 g7
./backend-build/bin/checkers_backend bot-step
./backend-build/bin/checkers_backend move bot a5 c7
```

In PowerShell use `.\backend-build\bin\checkers_backend.exe` in place of `./backend-build/bin/checkers_backend`. Use this sequence in a clean folder or on a separate backend copy. The CLI saves in its current working directory. Qt uses its per-user application data directory. To share a save between them, use the UI's **Export Save** and **Import Save**. The same file stores player names, scores, match and challenge slots, legal turn progress, timestamps, and recent moves. Import replaces the saved snapshot after confirmation.

At the end of any game, a result card appears over the board, explains the result, and offers **Play Again** or **Main Menu**. In local two-player games the card names the winner.

## Live demonstration

**Play vs Bot** starts on the complete board with 12 red and 12 white pieces. Make a move such as c3 to d4, then watch the bot reply. **Continue Game** resumes the saved two-player game, not a practice mode. To show the optional short challenge:

1. Set the physical board with **Red: a1, c3, a5** and **White: d4, f6, c7**. Keep a1 dark and Red moving toward row 8.
2. Open **Beat the Bot (Challenge)**. The first legal turn is a double jump: **c3 → e5 → g7**. A quiet move with the a1 piece is forbidden.
3. Watch the bot play **c7 → b6**; then Red wins with **a5 → c7**. The challenge does not change the regular match score.
4. In **Play with a Friend**, make a legal move, return to the menu, and immediately open **Continue Game** to show the position, turn and running countdown. **Export Save** gives you the text file to show separately. If the turn has already timed out, reopening shows the result instead of resetting the clock.

## File order

1. `backend/checkers.h` — data structures and function declarations.
2. `backend/checkers.cpp` — legal moves, capture chains, promotion, deadline and bot.
3. `backend/save.h` — profile and save interface.
4. `backend/save.cpp` — text serialization, validation and file writes.
5. `backend/main.cpp` — independently runnable CLI and scoring.
6. `ui/board.h` and `ui/board.cpp` — board drawing, input and the capture effect.
7. `ui/backendclient.h` and `ui/backendclient.cpp` — process bridge.
8. `ui/main.cpp` — Qt screens, names, menu, game flow and appearance.
9. `CMakeLists.txt` — separate build targets.
10. `tests/core_tests.cpp` — C++ checks for rules and saves.

The folding wood board and stamped pieces are drawn in Qt from a visual reference. The darker walnut pieces play the red side; maple plays white. Kings are stacked and marked with a gold diamond and rim. On promotion, a gold ring expands briefly; game rules and timings are unchanged. The `++` capture effect is decorative. One ordinary completed match awards one win; a challenge awards none.
