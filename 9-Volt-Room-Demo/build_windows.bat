@echo off
setlocal
cl /nologo /std:c11 /O2 /W4 room_game_engine.c room_game_windows.c room_game_controller_xinput.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib /OUT:room_game_demo.exe
if errorlevel 1 exit /b %errorlevel%
echo Built room_game_demo.exe
