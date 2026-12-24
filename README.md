# Atari 2600 Chess

A chess engine for an unmodified Atari 2600 (1977). It uses only the console's own 128 bytes of memory: no extra RAM on the cartridge.

**[Play it in your browser](https://olaugh.github.io/atari-2600-chess/)** or [download the ROM](docs/atari-2600-chess.df) (128 KB, "DF" bank switching) for your own emulator.

## The switches

| Switch | In Stella | What it does |
|---|---|---|
| Left difficulty B | F6 | Quick: about 10 seconds a move |
| Left difficulty A | F5 | Stronger: a full-depth search, up to 3 minutes a move. If you go back to B while it is thinking, it moves within about 20 seconds. |
| Game Select | F1 | The Atari makes this move and you take the other side. Press it first to play Black. |
| Game Reset | F2 | New game, with you as White |

The right difficulty and TV type switches do nothing.

Move the cursor with the joystick. Fire picks up a piece, then puts it down; fire on the same square to let go of it. Castle by moving the king two squares. The dot and the brighter piece show the last move, and the screen pulses blue while the Atari is thinking.

Known limits: pawns always become queens, and draws by repetition or the 50-move rule are not announced. It has been tested in emulators, not yet on a real console.

## How strong is it?

Matches in emulation. Scores are the Atari's.

| Setting | Opponent | Games | Score |
|---|---|---|---|
| A, 40 moves in 2 hours | Stockfish 16 limited to 1500 | 300 | 70.5% |
| A, 40 moves in 2 hours | Stockfish 16 limited to 1700 | 300 | 54.7% |
| 10 seconds a move | Stockfish 16 limited to 1500 | 300 | 50.7%* |
| 10 seconds a move | Stockfish 16 limited to 1700 | 300 | 39.2%* |
| 10 seconds a move | Microchess (1976), its strongest level, 21 to 68 seconds a move | 100 | 98.5% |
| 1 second a move | Microchess (1976), its strongest level | 100 | 92.5% |

\* Measured with an earlier version of the cartridge.

Stockfish had 0.1 seconds a move. Its limited levels are not human ratings, so read these as a comparison, not as a FIDE rating.

## How it works

- **Memory:** 64 of the 128 bytes are the board. A square needs five bits, so the three spare bits of each square hold other things, such as the best move so far. There is no room for a hash table or a list of moves: moves are found by scanning the board, again for each move tried.
- **Search:** alpha-beta with iterative deepening, up to five full plies and then captures, eight plies at most; null-window search, futility pruning and late-move reductions.
- **Evaluation:** computer-tuned piece placement, king safety and other terms, kept up to date as pieces move.
- **Opening book:** in the cartridge's spare ROM, chosen with Stockfish's help.
- **Display:** sixteen pieces a row are more than the console can draw at once, so alternate files are drawn on alternate scan lines, as in Atari's own Video Chess. The black marks at the left of a full TV picture are a side effect of that.
- **Assembly:** the 6507 code is written for this project's own small assembler (`asm/a65.py`). A C program plays exactly the same moves and searches exactly the same positions, which is how the assembly is tested.

## Building

Python 3, a C compiler and make:

```
make          # the cartridge: asm/chess.df
make test     # checks it against the C version
make uci      # build/atarichess: the cartridge as a UCI engine
```

| Folder | Contents |
|---|---|
| `asm/` | The cartridge: search, moves, display and joystick code, tuned tables, opening book, assembler, 6507 simulator |
| `model/` | The same engine in C |
| `test/` | Comparison of the two |
| `opponents/` | Runs chess programs of the 1970s as UCI engines, with their time counted as on the original machines. The programs themselves are not included. |
| `docs/` | The web page |
| `web/` | How the web page's emulator is built |

## The web page's emulator

It is [Stella](https://stella-emu.github.io/) 7.0, copyright 1995–2024 Bradford W. Mott, Stephen Anthony and the Stella Team, compiled to WebAssembly under the GNU General Public License, version 2 or later ([license](docs/stella-LICENSE.txt)). `web/stella_web.cpp` is under the same license. The [release](https://github.com/olaugh/atari-2600-chess/releases) holds the complete Stella source; `web/build.sh` makes our one change to it and builds it.

This is a hobby project, not connected with Atari.
