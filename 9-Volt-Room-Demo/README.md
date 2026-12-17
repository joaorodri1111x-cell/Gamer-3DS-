# 9-Volt's Room C Demo

This package contains a C demo of the room-game state engine. On Windows, it opens a graphical, mouse-and-controller-playable room instead of a terminal. The Windows build accepts Xbox controllers through XInput and includes keyboard fallback controls.

## Run on Windows

Open a Visual Studio Developer Command Prompt with the Windows SDK installed, then run:

```bat
build_windows.bat
room_game_demo.exe
```

The app opens directly into the game window. Click the on-screen action cards, use the keyboard, or connect an Xbox-compatible controller. Controller input uses the Windows XInput DLL loaded at runtime.

| Xbox controller | Keyboard | Action |
| --- | --- | --- |
| A | C | Clear a level, or attack the Roaring Knight |
| B | E | Evict Mom from the TV |
| X | T | Trigger Mom emerging from the TV |
| Y | M | Toggle Daytime Chill / Sneak mode |
| Left bumper | D | Trigger a door approach |
| Right bumper | W | Trigger a window shadow |
| Start | P | Simulate the selected player's catch |
| D-pad up/down | 1/2 | Select player |
| D-pad left/right | Left/right arrows | Browse GamePad minigames |
| View/Back | Q | Quit |

The room includes a drawn Wii U GamePad with a selectable minigame screen: Night Watch, TV Eviction, Balloon Run, and Knight Duel. Use the D-pad or arrow keys to browse; click a tile to select it. The Level 500 button/`5` and Level 1000 button/`0` remain available for progression demos.

With MinGW-w64 installed, `make windows` builds the graphical `room_game_demo.exe`. On non-Windows systems, run `make` to build and run the terminal smoke-test harness.

Run `make test` to verify the Roaring Knight damage and defeat flow.
