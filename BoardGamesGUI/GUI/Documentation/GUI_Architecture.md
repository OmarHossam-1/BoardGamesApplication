# BoardVerse — GUI Architecture

## 1. Design Principles
- **Strict Preservation of Existing Code:** All original files in `Board-Games-Application/` (`BoardGame_Framework.h`, all 12 game `.h`/`.cpp` files, `main.cpp`, and `Board-Games-Application.vcxproj`) remain untouched.
- **Native Windows Desktop Application:** Built with C++20, Win32, Direct2D, DirectWrite, WIC (Windows Imaging Component), DWM, and XAudio2 — zero external dependencies, single self-contained Visual Studio project (`BoardGamesGUI.vcxproj`) in `Board-Games-Application.sln`.
- **Event-Driven Engine Integration:** Uses `bgf::GameEngine<T>::submit_move()`, `step_ai()`, `get_status()`, `get_status_message()`, `get_current_player()`, and `get_board()` via `IGameSession` composition (never inheriting from `GameEngine<T>`).

---

## 2. Layer & Directory Structure

```
BoardGamesGUI/
├── GUI/
│   ├── Application/
│   │   ├── WinMain.cpp          # Entry point, DPI awareness, COM/GDI/D2D lifecycle
│   │   ├── App.h / App.cpp      # Main Win32 window, custom caption hit-test, 60fps loop
│   │   └── Theme.h              # BoardVerse palette, typography, spacing constants
│   ├── Core/
│   │   ├── GameMetadata.h       # GameId, Category, BoardLayoutKind, GameInfo structs
│   │   ├── GameRegistry.h/.cpp  # Catalog of the 12 games, search/category filtering
│   │   ├── GameSession.h/.cpp   # IGameSession, TypedGameSession<T>, MisereBoardAdapter
│   │   ├── GameFactory.h/.cpp   # Instantiates boards, players, Smart AIs, GameEngines
│   │   ├── GameController.h/.cpp# Async AI execution, move validation, turn state, audio cues
│   │   ├── UserProfileStore.h/.cpp # Local persistence (Favorites, Recently Played, Settings)
│   │   ├── AudioManager.h/.cpp  # XAudio2 looping music + multi-voice SFX + volume control
│   │   └── AssetManager.h/.cpp  # WIC -> ID2D1Bitmap loader with safe missing-asset fallback
│   ├── Components/
│   │   ├── D2DHelpers.h/.cpp    # Text formatting, rounded cards, gradients, vector icons
│   │   ├── Sidebar.h/.cpp       # Left navigation rail with active indicator & icons
│   │   ├── GameCard.h/.cpp      # Library card rendering + hover animation + favorite hit-test
│   │   ├── GameBoardRenderer.h/.cpp # Dedicated renderers for all 12 game board layouts
│   │   └── Dialogs.h/.cpp       # Game instructions modal & custom dark text input widget
│   ├── Screens/
│   │   ├── SplashScreen.h/.cpp  # Cinematic intro with staged fade-in & real asset progress
│   │   ├── HomeScreen.h/.cpp    # Dashboard, featured carousel, search, filters, library grid
│   │   ├── PlayerSetupScreen.h/.cpp # Dynamic P1/P2 configuration, symbol/depth options
│   │   ├── GameplayScreen.h/.cpp# Center board, player HUDs, letter/number pickers, controls
│   │   ├── ResultScreen.h/.cpp  # Victory/Draw overlay with confetti/pulse & navigation
│   │   └── SettingsScreen.h/.cpp# Audio toggles/sliders, window prefs, theme & about info
│   └── Documentation/
│       ├── GameCompatibility.md
│       └── GUI_Architecture.md
├── Assets/
│   ├── Images/
│   │   ├── Logo/
│   │   ├── Games/               # 12 bespoke game thumbnails
│   │   ├── Avatars/
│   │   └── Backgrounds/
│   ├── Icons/
│   └── Sounds/
│       ├── Music/
│       └── Effects/
└── BoardGamesGUI.vcxproj
```

---

## 3. Session & Engine Flow

1. **Game Selection & Setup (`HomeScreen` -> `PlayerSetupScreen`):**
   - `GameRegistry` provides accurate capabilities (`supportsSmartAI`, `supportsDepth`, `usesIntBoard`, `customRules`, etc.).
   - `PlayerSetupScreen` exposes only supported player types (`Human`, `Random Computer`, and `Smart AI` when `supportsSmartAI == true`).
2. **Session Creation (`GameFactory` -> `GameController`):**
   - `GameFactory::create_session(...)` constructs the concrete `Board<T>`, two `Player<T>` instances (linking `board_ptr` for Smart AIs that require it), and `bgf::GameEngine<T>`, wrapped in `TypedGameSession<T>`.
3. **Gameplay Loop (`GameplayScreen` + `GameController`):**
   - Human click -> `GameBoardRenderer` maps screen point to `(row, col)` (plus origin cell for 4x4, letter for Word, or number for Numerical) -> `GameController::submit_human_move(...)` -> `engine.submit_move(move)`.
   - If the active player after the move is `RANDOM` or `AI`, `GameController` dispatches `engine.step_ai()` on a worker thread and notifies the UI via `WM_BV_AI_COMPLETE`.
   - `GameplayScreen` queries `session->get_display_cells()` (sourced directly from `Board<T>::get_display_matrix()`) so Memory Tic-Tac-Toe hiding/revealing and Infinity Tic-Tac-Toe vanishing marks reflect exact engine state.
4. **Completion (`ResultScreen`):**
   - Inspects `session->get_status()` (`WIN`, `LOSE`, `DRAW`) and `session->get_winner_index()` so `LOSE` (SUS, 5x5, Misere) attributes victory to `1 - current_turn`.
