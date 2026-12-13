# Snake AI in C++

The [Snake game](../snake/) from the first video, now playing itself. Six bots, from a
10-line greedy rule to a pathfinder that can fill the whole board, and three learners that
figure out the game from rewards alone: a Q-table, a Q-table with better eyes, and a small
neural network trained from scratch (deep Q-learning). Standard library only, Linux and macOS.

Each file in `steps/` is the complete program at the end of that step of the video:

| Step | File | What it adds |
|---|---|---|
| 1 | [step1.cpp](steps/step1.cpp) | A `Game` struct with no keyboard, and a greedy bot: walk towards the food |
| 2 | [step2.cpp](steps/step2.cpp) | Breadth-first search: the shortest path to the food, around the body |
| 3 | [step3.cpp](steps/step3.cpp) | Safe pathfinding: only eat if you can still reach your own tail afterwards |
| 4 | [step4.cpp](steps/step4.cpp) | Q-learning: 11 yes/no facts, 3 actions, rewards; watch it learn over 5000 games |
| 5 | [step5.cpp](steps/step5.cpp) | Better eyes: a flood fill tells the learner how much room each move leaves |
| 6 | [step6.cpp](steps/step6.cpp) | Deep Q-learning: a 22→64→64→3 neural network with backprop, replay memory and a target network |
| 7 | [step7.cpp](steps/step7.cpp) | The showdown: all six bots, 1000 games each, same food, and how each game ended |

## Build and run

```bash
g++ -std=c++17 -O2 steps/step7.cpp -o snake_ai
./snake_ai showdown   # benchmark every bot (about 3 minutes the first time)
./snake_ai deep       # watch one bot: greedy, bfs, safe, learn, room or deep
./snake_ai train      # retrain the neural network, then watch it
```

Press **+** and **-** to change the speed, **Q** to quit.

The first time you run `deep` or `showdown`, the network trains for about a minute and saves
itself to `snake.weights`. After that it loads instantly.

## Results

1000 games each on the 20×12 board. A game ends when the snake crashes, fills the board, or
starves (480 moves without food):

| Bot | Avg score | Best | Crashed | Starved | Full board |
|---|---|---|---|---|---|
| greedy | 27.8 | 65 | 1000 | 0 | 0 |
| BFS | 47.3 | 83 | 1000 | 0 | 0 |
| safe BFS | 111.5 | **237 (perfect game)** | 0 | 899 | 101 |
| Q-learning | 24.9 | 58 | 1000 | 0 | 0 |
| Q-learning + room | 76.2 | 183 | 997 | 3 | 0 |
| deep Q-learning | **135.6** | 192 | 270 | 730 | 0 |

The deep Q-learner's score depends on its random seed. Over 9 training runs (seeds 1 to 9) its
average was between 119 and 176, and the code ships with seed 2, a typical run. One of the
nine (seed 8) had a perfect game.

Training is reproducible: the same compiler on the same machine gives the same numbers every
time. On other compilers or platforms (for example clang on macOS) the numbers can differ
slightly, because floating-point math may be rounded a little differently.

## A rule change from the first video

In the original game, moving into the cell your tail is leaving killed you. Here the tail moves
out of the way first, as in classic Snake. Bots that chase their own tail depend on it.

## Ideas to keep going

- Give the network the board itself instead of hand-picked facts (a convolutional network)
- Find a Hamiltonian cycle: a path that never loses, then add shortcuts to make it fast
- Mix the two: let the network choose, but let safe BFS veto moves that lose the tail
