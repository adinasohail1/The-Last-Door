# The Last Door

A 2D escape room puzzle game written in C++ with SFML 3. You are locked in a room: solve four puzzles about Object-Oriented Programming, open the treasure chest, take the key and escape.

![Title screen](screenshots/title.png)

## Screenshots

| The letter | The room |
|:---:|:---:|
| ![Letter screen](screenshots/letter.png) | ![Room](screenshots/room.png) |

![Puzzle dialog](screenshots/puzzle.png)

## Features

- Point-and-click room exploration
- Four puzzles based on the pillars of OOP
- Chest code lock and two final riddles
- Score, timer and inventory
- Two hints per game (5 points each)
- Sound effects, animated lighting and fullscreen mode

## How to Play

1. Click objects in the room to inspect them.
2. Solve the four puzzles to collect four digits.
3. Enter the code on the chest and answer its riddle to get the key.
4. Go to the main door and solve the last riddle.

## Controls

| Input | Action |
|---|---|
| Left click | Interact |
| Keyboard | Type answers |
| Enter | Submit |
| Backspace | Delete |
| Esc | Go back |
| F11 | Toggle fullscreen |

## Build and Run

You need a C++17 compiler and [SFML 3](https://www.sfml-dev.org/) (SFML 2 will not work).

From the project folder:

```bash
g++ -std=c++17 Source/*.cpp -IHeaders -o TheLastDoor -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
./TheLastDoor
```

If SFML is not in your compiler's default path, add `-I<SFML>/include -L<SFML>/lib`. On Windows, the SFML DLLs must be next to the `.exe` if you link dynamically.

Run the game from the project folder, because it loads files from `Asset/`.

## Project Structure

```
TheLastDoor/
├── Asset/          Images, fonts, sound
├── Headers/        Class declarations
├── Source/         Game code (main.cpp) and classes
└── screenshots/    Images used in this README
```
