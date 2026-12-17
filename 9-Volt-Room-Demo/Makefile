CC ?= cc
MINGW_CC ?= x86_64-w64-mingw32-gcc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Werror
SOURCES = room_game_engine.c room_game_demo.c room_game_controller_xinput.c
WINDOWS_SOURCES = room_game_engine.c room_game_windows.c room_game_controller_xinput.c

.PHONY: all test windows clean

all: room_game_demo

room_game_demo: $(SOURCES) room_game_spec.h room_game_controller.h
	$(CC) $(CFLAGS) $(SOURCES) -o $@

room_game_tests: room_game_engine.c room_game_tests.c room_game_spec.h
	$(CC) $(CFLAGS) room_game_engine.c room_game_tests.c -o $@

test: room_game_tests
	./room_game_tests

windows: $(WINDOWS_SOURCES) room_game_spec.h room_game_controller.h
	$(MINGW_CC) $(CFLAGS) $(WINDOWS_SOURCES) -mwindows -lgdi32 -luser32 -o room_game_demo.exe

clean:
	rm -f room_game_demo room_game_tests room_game_demo.exe
