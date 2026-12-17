# 9-Volt's Room C Demo

This repository contains a small C demo of the room-game state engine. On Windows, it runs as an interactive console app and accepts Xbox controllers through XInput. A keyboard fallback is included.

## Run on Windows

Open a Visual Studio Developer Command Prompt with the Windows SDK installed, then run:

```bat
build_windows.bat
room_game_demo.exe
```

Connect an Xbox-compatible controller before or after launching the demo. Controller input uses the Windows XInput DLL loaded at runtime; no controller is required to use the keyboard.

| Xbox controller | Keyboard | Action |
| --- | --- | --- |
| A | C | Clear a level, or attack the Roaring Knight |
| B | E | Press the TV eviction button |
| X | T | Trigger Mom emerging from the TV |
| Y | M | Toggle Daytime Chill / Sneak mode |
| Left bumper | D | Trigger a door approach |
| Right bumper | W | Trigger a window shadow |
| Start | P | Simulate the selected player's catch |
| D-pad up/down | 1/2 | Select player |
| D-pad left | 5 | Jump to the Level 500 unlock demo |
| D-pad right | 0 | Start the Level 1000 boss demo |
| View/Back | Q | Quit |

With MinGW-w64 installed, `make windows` builds the same `room_game_demo.exe`. On non-Windows systems, run `make` to build the smoke-test harness and `./room_game_demo` to run it.

Run `make test` to verify the Roaring Knight damage and defeat flow.
