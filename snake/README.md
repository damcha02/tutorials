# Snake in C++

Snake in your terminal, built from scratch. It uses only the C++ standard library plus POSIX
terminal calls, so it runs on Linux and macOS.

Each file in `steps/` is the complete program at the end of that step of the video:

| Step | File | What it adds |
|---|---|---|
| 1 | [step1.cpp](steps/step1.cpp) | The board: draw the walls, one string per frame |
| 2 | [step2.cpp](steps/step2.cpp) | The snake: `Point`, a `std::deque` body, ANSI colours |
| 3 | [step3.cpp](steps/step3.cpp) | Movement: game loop, wrap-around, redraw in place |
| 4 | [step4.cpp](steps/step4.cpp) | Keyboard input: raw, non-blocking terminal (RAII) |
| 5 | [step5.cpp](steps/step5.cpp) | Food: random spawning, growing |
| 6 | [step6.cpp](steps/step6.cpp) | Game over: walls, self-collision, score, speed-up |

## Build and run

```bash
g++ -std=c++17 -O2 steps/step6.cpp -o snake && ./snake
```

Controls: **W A S D** to steer, **Q** to quit.

## Ideas to keep going

- Save a high score to a file
- Add a pause key
- Fix the known bug: two quick key presses within one tick can still turn the snake into itself
