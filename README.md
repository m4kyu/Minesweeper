# Minesweeper: A Legendary Logic Puzzle Game 

[Minesweeper](https://en.wikipedia.org/wiki/Minesweeper_(video_game)) is a legendary logic puzzle video game, now brought to Linux! The objective of the game is simple: uncover all the tiles on the grid without triggering any hidden mines. With each tile uncovered, a number will reveal how many mines are adjacent to that tile, and using logic and deduction, players can avoid the mines while clearing the board.
 
![](img/screenshot.png)

## Minesweeper Rules
**Objective:** Clear the grid without triggering any hidden mines.

**Gameplay:**

- Click on a square to reveal what's underneath.

- If a square contains a number, it shows how many mines are in adjacent squares.

- If a square contains a mine, you lose the game.

- Right-click to flag a square you suspect contains a mine.

**Winning:** Successfully uncover all non-mined squares or flag all mines before triggering one.

## TODO
- [x] Add a graphical level picker
- [ ] Create a console version (ncurses)
- [ ] Add the ability to import/export games
- [ ] Refactor code

## Installation
Minesweeper uses [raylib](https://www.raylib.com/) for rendering, to install it for Arch linux you can type 
```
sudo pacman -S raylib
```

Then to compile game 
```
git clone https://github.com/m4kyu/Minesweeper.git
cd Minesweeper
make
```

## Usage

Run `make run` or `./bin/Minesweeper` from the repository root. Choose Beginner,
Intermediate, Expert, or Custom, then select **Start game**. Custom starts
with a 24 × 24 field and 60 mines.

Select **Change level** during play to choose another board. Cancel or press
Escape to resume the current game. Click the smiley to restart the current level.

To start a specific board directly, run:

```sh
./bin/Minesweeper <width> <height> <mines>
```
