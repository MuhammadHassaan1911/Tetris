# Tetris (C++ / raylib)

A beginner-level Tetris game written in C++ with [raylib](https://www.raylib.com/), built by **Team Q&Q Associates** for our Programming Fundamentals (PF) course project.

Seven blocks fall into a 10 x 20 grid. Clear rows to score, earn points to speed up the game and raise your multiplier, and spend points in the shop on a chosen next block or a bomb. A joker comments on what you just did, and a flame appears when you are on a hot streak.

## Features

**Core gameplay**
- Left/right movement, clockwise and counter-clockwise rotation with wall kicks
- Soft drop and hard drop (1 point per row travelled)
- Next block preview and a ghost outline showing where the block will land
- Fair block order: blocks come from a shuffled set of all seven shapes
- Lock delay: a short pause after landing to slide or rotate before the block locks

**Scoring and difficulty**
- Line bonus: 1 line = 10, 2 = 25, 3 = 40, 4 = 55 (times your multiplier)
- Score multiplier rises by 0.5 for every 500 points earned
- Fall speed starts at 1 block per second and rises by 0.5 for every 500 points
- On-screen score, high score, highest line, game timer (stops while paused) and bomb count
- Danger highlight: the stack glows red when it gets within four rows of the top

**Menus and saving**
- Pause menu (resume, shop, quit) and a game over screen
- Top 10 leaderboard with player names, saved to and loaded from `leaderboard.txt`
- Quitting a game does not record the score

**Shop**
- Opened with **Tab** (or from the pause menu); the game is paused while it is open
- Buy Block (100 points): choose which block comes next
- Bomb (250 points): place it on an empty cell to destroy the blocks around it, and the blocks above fall down

**Extras**
- **Joker:** short jokes read from `Joker.txt` appear on screen when you buy a block or bomb, place a bomb, can't afford something, get in danger, or beat the high score. Jokes already shown are tracked so they don't repeat until the list runs out.
- **Fire streak:** a flame icon lights up when you clear a line with three pieces in a row, and goes out when a piece lands without clearing one.
- **Sound effects:** line clears, bombs, game over, purchases and more. The sounds are generated in code, so no audio files are needed.

## Controls

| Key | Action |
| --- | --- |
| A / Left arrow | Move left |
| D / Right arrow | Move right |
| E / Up arrow | Rotate clockwise |
| W | Rotate counter-clockwise |
| S / Down arrow | Soft drop |
| Space | Hard drop |
| B | Place a bomb (if you have one) |
| Tab | Open the shop |
| P / Esc | Pause |

While placing a bomb, move the cursor with the mouse, WASD or the arrow keys, and place it with a click or Enter.

## Building and running

You need a C++ compiler and raylib installed (version 4.0 or newer).

**Windows (MinGW / w64devkit)**
```
g++ Tetris.cpp -o tetris -lraylib -lopengl32 -lgdi32 -lwinmm
```

**Linux**
```
g++ Tetris.cpp -o tetris -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
```

Run the game **from the folder that contains `Joker.txt`**, because `leaderboard.txt` and `Joker.txt` are read from the current folder. If `Joker.txt` can't be found, the game still runs and the joker box says so.

## Joker.txt format

One joke per line, written as `TAG|joke text`:

```
BUY_BLOCK|joke shown after buying a block
BUY_BOMB|joke shown after buying a bomb
PLACE_BOMB|joke shown when a bomb is placed
NOT_ENOUGH|joke shown when you can't afford something
DANGER|joke shown when the stack gets close to the top
NEW_RECORD|joke shown when you beat the high score
```

Lines starting with `#` and blank lines are ignored. A line with no tag can be used for any event. Use plain text only, because raylib's default font can't draw emojis or curly quotes.

## Project structure

```
Tetris.cpp        game source
Joker.txt         joke lines
leaderboard.txt   created automatically when a score is saved
```

## Programming Fundamentals concepts used

Variables and data types, conditionals (`if`/`else`, `switch`), loops, functions (including pass by reference), 1-D, 2-D and 4-D arrays, file handling (`fstream`), random numbers (`<random>`), and C-style strings.

## Team

**Q&Q Associates**

| Member | Features |
| --- | --- |
| Muhammad Hassaan | Left/right movement, rotation, soft drop, hard drop, destination highlight, fair block order, lock delay, bombs |
| Abdullah Qureshi | Score, line completion multiplier, score multiplier, time lag decrease, time spent, high score, leaderboard, shop menu, buy block |
| Muhammad Saad Siddiqui | Next block, current highest line, danger highlight, pause menu, game over screen, joker, fire streak, sound effects |

- Muhammad Hassaan: [GitHub](https://github.com/MuhammadHassaan1911) | [LinkedIn](https://www.linkedin.com/in/muhammad-hassaan-8b864737a/)
- Abdullah Qureshi: [Github](https://github.com/abdullahqureshi6697-hue) | [linkedIn](https://www.linkedin.com/in/abdullah-qureshi-4ab4b9325/)
- Muhammad Saad Siddiqui: [GitHub](https://github.com/UnknownKjiba) | [LinkedIn](https://www.linkedin.com/in/saad-siddiqui-440235311)
