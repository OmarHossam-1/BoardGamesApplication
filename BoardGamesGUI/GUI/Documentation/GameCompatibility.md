# BoardVerse — Game Compatibility Report

This report documents the exact classes, move representations, AI capabilities, board layouts, win/draw/lose mechanics, and GUI integration strategy for all **12 selected games** in the existing `Board-Games-Application` codebase, based on direct inspection of `BoardGame_Framework.h`, `main.cpp`, and every game header/implementation file.

---

## 1. Compatibility Matrix (All 12 Games)

| # | Game | Category | Template `T` | Board Class | Layout / Size | Move Representation | RandomPlayer | Smart AI Class | `GameEngine<T>` Compatible | GUI Integration Notes |
|---:|---|---|---|---|---|---|---|---|---|---|
| 1 | **SUS** | Individual | `char` | `SUS_Board` | 3x3 (`'.'` blank) | `(row, col, 'S'\|'U')` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`SUS_SmartAI`) | Yes | P1 chooses `'S'` or `'U'`, P2 gets opposite. Uses both `is_win` & `is_lose` at `n_moves == 9`. Live scores via `get_score('S'/'U')`. |
| 2 | **Four-in-a-Row** | Individual | `char` | `FourInARowBoard` | 6x7 (`'.'` blank) | `(row, col, 'X'\|'O')` — uses `col` (`y`), drops to lowest empty row | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`FourInARowSmartAI`) | Yes | Clicking any cell in column `c` submits `Move<char>(0, c, sym)`. |
| 3 | **5x5 Tic-Tac-Toe** | Individual | `char` | `FiveByFiveBoard` | 5x5 (`' '` blank) | `(row, col, 'X'\|'O')` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`FiveByFiveSmartAI`) | Yes | Ends at `n_moves == 24` (1 cell remains empty). Uses `is_win`, `is_lose`, `is_draw`. Live 3-in-a-row counts via `count_three()`. |
| 4 | **Word Tic-Tac-Toe** | Individual | `char` | `WordBoard` | 3x3 (`' '` blank) | `(row, col, 'A'..'Z')` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`WordSmartAI`) | Yes | Requires `dic.txt` path passed to `WordBoard(dictPath)`. Human chooses letter `A-Z` + cell `(r, c)`. |
| 5 | **Misere Tic-Tac-Toe** | Individual | `char` | `MisereBoard` | 3x3 (`' '` blank) | `(row, col, 'X'\|'O')` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`MisereMinimaxPlayer`)* | Yes (with GUI adapter) | *See Section 2: `MisereBoard::undo_move` checks `board[x][y] != ' '` instead of `== ' '`. GUI uses `MisereBoardAdapter : MisereBoard` overriding `undo_move` and `clone` without modifying original files. |
| 6 | **Diamond Tic-Tac-Toe** | Individual | `char` | `DiamondBoard` | 5x5 diamond (`\|r-2\|+\|c-2\|<=2`, 13 cells; `'#'` outside) | `(row, col, 'X'\|'O')` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`DiamondMinimaxPlayer`) | Yes | Only 13 valid cells inside diamond. Win requires simultaneous line of >= 4 and line of >= 3 in different directions. |
| 7 | **4x4 Tic-Tac-Toe** | Individual | `char` | `FourByFourBoard` | 4x4 (`'.'` blank; 4 `'X'` & 4 `'O'` starting tokens) | `(to_x, to_y, 'X'\|'O', from_x, from_y)` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`FourByFourAIPlayer`, configurable `depth`, default 4) | Yes | Piece-sliding move: select source own token, then adjacent orthogonal empty destination. Draw at `n_moves >= 100` or no valid moves. |
| 8 | **Pyramid Tic-Tac-Toe** | Individual | `char` | `PyramidBoard` | 3x5 pyramid (`y >= 2-x && y <= 2+x`, 9 cells; `' '` invalid, `'.'` empty) | `(row, col, 'X'\|'O')` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`PyramidAIPlayer`) | Yes | Renders 1-3-5 stepped pyramid cells. Only `is_valid_cell(r, c)` cells are interactive. |
| 9 | **Numerical Tic-Tac-Toe** | Group | **`int`** | `NumericalBoard` | 3x3 (`0` blank) | `(row, col, 1..9)` — P1 odd `{1,3,5,7,9}`, P2 even `{2,4,6,8}` | Yes (`bgf::RandomPlayer<int>`) | **No** | Yes (`GameEngine<int>`) | Uses `bgf::Board<int>` and `bgf::GameEngine<int>`. No Smart AI implemented. GUI tracks unused odd/even digits from board state. |
| 10 | **Infinity Tic-Tac-Toe** | Group | `char` | `InfinityBoard` | 3x3 (`' '` blank) | `(row, col, 'X'\|'O')` | Yes (`bgf::RandomPlayer<char>`) | **No** | Yes | After `n_moves > 6`, oldest placed mark vanishes from board (`move_history`). `is_draw` is always `false`. No Smart AI implemented. |
| 11 | **Memory Tic-Tac-Toe** | Group | `char` | `MemoryXOBoard` | 3x3 (`' '` blank) | `(row, col, 'X'\|'O')` | Yes (`bgf::RandomPlayer<char>`) | **No** | Yes | `get_display_matrix()` hides marks as `'#'` until `game_finished()`. Clicking occupied cell wastes turn (`was_last_move_wasted()`). No Smart AI implemented. |
| 12 | **Classic Tic-Tac-Toe (X-O)** | Classic | `char` | `XOBoard` | 3x3 (`' '` blank) | `(row, col, 'X'\|'O')` | Yes (`bgf::RandomPlayer<char>`) | **Yes** (`XOMinimaxPlayer`) | Yes | Standard 3x3 X-O with full Minimax AI (`clone()` + `undo_move()`). |

---

## 2. Detailed Integration Findings & Edge Cases

### 2.1 Smart AI Availability Summary
- **Supported (8 games):**
  1. SUS (`SUS_SmartAI`)
  2. Four-in-a-Row (`FourInARowSmartAI`)
  3. 5x5 Tic-Tac-Toe (`FiveByFiveSmartAI`)
  4. Word Tic-Tac-Toe (`WordSmartAI`)
  5. Misere Tic-Tac-Toe (`MisereMinimaxPlayer` — via GUI-side `MisereBoardAdapter`)
  6. Diamond Tic-Tac-Toe (`DiamondMinimaxPlayer`)
  7. 4x4 Tic-Tac-Toe (`FourByFourAIPlayer` — supports configurable `depth` parameter, default 4)
  8. Pyramid Tic-Tac-Toe (`PyramidAIPlayer`)
  9. Classic Tic-Tac-Toe (`XOMinimaxPlayer`)
  *(Correction: 9 games have Smart AI classes! All 8 Individual games + Classic XO = **9 Smart AI games**; all **3 Group games** — Numerical, Infinity, Memory — do **not** have Smart AI classes.)*
- **Not Supported (3 Group games):**
  - Numerical Tic-Tac-Toe: Human & Random Computer only.
  - Infinity Tic-Tac-Toe: Human & Random Computer only.
  - Memory Tic-Tac-Toe: Human & Random Computer only.

### 2.2 Misere Tic-Tac-Toe (`MisereBoard::undo_move`) Adapter Note
In `MisereBoard.cpp` (lines 20–32):
```cpp
bool MisereBoard::undo_move(const Move<char>& move) {
    ...
    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }
    board[x][y] = ' ';
    n_moves--;
    return true;
}
```
The condition `board[x][y] != ' '` rejects undoing any occupied cell, which breaks `MisereMinimaxPlayer::minimax()` recursion because `sim_board->undo_move(m)` leaves moves on the cloned board. Also `MisereConsoleUI::setup_players()` did not wire `MisereMinimaxPlayer`.

**GUI-Side Solution (Zero modification to original files):**
`BoardGamesGUI` defines `MisereBoardAdapter : public MisereBoard` that overrides virtual `undo_move()` (checking `board[x][y] == ' '`) and virtual `clone()` (returning `std::make_unique<MisereBoardAdapter>(*this)`). Because `MisereMinimaxPlayer::choose_move()` invokes `get_board_ptr()->clone()` and calls virtual `b->undo_move(m)`, virtual dispatch routes to the adapter cleanly while leaving `MisereBoard.h` and `MisereBoard.cpp` completely untouched.

### 2.3 `GameEngine<T>` Win vs. Lose Turn Semantics
In `BoardGame_Framework.h` (`GameEngine<T>::submit_move`):
- When `boardPtr->is_win(active)` is true: `status = GameStatus::WIN`, `status_message = active.get_name() + " wins!"`, `current_turn` stays at `active`.
- When `boardPtr->is_lose(active)` is true (used by **SUS**, **5x5 Tic-Tac-Toe**, and **Misere Tic-Tac-Toe**): `status = GameStatus::LOSE`, `status_message = opponent.get_name() + " wins!"`, `current_turn` still points to `active` (the loser).
- **GUI Rule:** When `status == GameStatus::WIN`, winner is `players[current_turn]`. When `status == GameStatus::LOSE`, winner is `players[1 - current_turn]`.

### 2.4 `WordBoard` Dictionary Loading (`dic.txt`)
`WordBoard::WordBoard(const std::string& dict_file = "dic.txt")` opens `dict_file` using `std::ifstream`. When running `BoardGamesGUI.exe` from Visual Studio output directories (`x64\Debug`, `x64\Release`, etc.), `"dic.txt"` may not be in the current working directory. `GameFactory` resolves the path to `dic.txt` relative to the executable and source tree and passes the resolved path directly to `std::make_shared<WordBoard>(resolvedPath)`.

### 2.5 Dual Template Type (`char` vs `int`)
Eleven games use `bgf::Board<char>` / `bgf::GameEngine<char>`, while **Numerical Tic-Tac-Toe** uses `bgf::Board<int>` / `bgf::GameEngine<int>`. The GUI encapsulates both behind a clean polymorphic session interface `IGameSession` with concrete template wrapper `TypedGameSession<T>` (and game-specific state inspection helpers), avoiding any inheritance from `bgf::GameEngine<T>`.

### 2.6 Non-Blocking AI Execution
Smart AI search (`FourByFourAIPlayer`, `WordSmartAI`, `DiamondMinimaxPlayer`, etc.) runs inside `GameEngine<T>::step_ai()` on a background worker thread (with a short visual delay so rapid AI moves feel natural) and posts a custom Win32 message (`WM_BV_AI_COMPLETE`) back to the main UI window once finished, preventing any UI freeze during thinking.
