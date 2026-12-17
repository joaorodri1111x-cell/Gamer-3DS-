#include "room_game_controller.h"

#ifdef _WIN32
#include <stddef.h>
#include <windows.h>
#include <xinput.h>
#include <string.h>

typedef DWORD (WINAPI *XInputGetStateProc)(DWORD, XINPUT_STATE*);

static HMODULE xinput_module;
static XInputGetStateProc xinput_get_state;
static bool xinput_lookup_attempted;

static bool load_xinput(void) {
    static const char* const library_names[] = {
        "xinput1_4.dll",
        "xinput1_3.dll",
        "xinput9_1_0.dll"
    };

    if (xinput_lookup_attempted) return xinput_get_state != NULL;
    xinput_lookup_attempted = true;

    for (size_t i = 0; i < sizeof(library_names) / sizeof(library_names[0]); i++) {
        char system_path[MAX_PATH];
        UINT path_length = GetSystemDirectoryA(system_path, MAX_PATH);
        size_t directory_length;
        size_t name_length = strlen(library_names[i]);

        if (path_length == 0 || path_length >= MAX_PATH) return false;
        directory_length = path_length;
        if (system_path[directory_length - 1] != '\\') {
            if (directory_length + 1 >= MAX_PATH) return false;
            system_path[directory_length++] = '\\';
        }
        if (directory_length + name_length + 1 > MAX_PATH) continue;

        memcpy(system_path + directory_length, library_names[i], name_length + 1);
        xinput_module = LoadLibraryA(system_path);
        if (xinput_module) {
            FARPROC address = GetProcAddress(xinput_module, "XInputGetState");
            if (address && sizeof(address) == sizeof(xinput_get_state)) {
                memcpy(&xinput_get_state, &address, sizeof(xinput_get_state));
            }
            if (xinput_get_state) return true;
            FreeLibrary(xinput_module);
            xinput_module = NULL;
        }
    }

    return false;
}

static uint32_t map_pressed_buttons(WORD buttons) {
    uint32_t actions = RG_ACTION_NONE;

    if (buttons & XINPUT_GAMEPAD_BACK) actions |= RG_ACTION_QUIT;
    if (buttons & XINPUT_GAMEPAD_A) actions |= RG_ACTION_CLEAR_OR_ATTACK;
    if (buttons & XINPUT_GAMEPAD_B) actions |= RG_ACTION_EVICT_TV;
    if (buttons & XINPUT_GAMEPAD_X) actions |= RG_ACTION_TV_THREAT;
    if (buttons & XINPUT_GAMEPAD_Y) actions |= RG_ACTION_TOGGLE_MODE;
    if (buttons & XINPUT_GAMEPAD_LEFT_SHOULDER) actions |= RG_ACTION_DOOR_THREAT;
    if (buttons & XINPUT_GAMEPAD_RIGHT_SHOULDER) actions |= RG_ACTION_WINDOW_THREAT;
    if (buttons & XINPUT_GAMEPAD_START) actions |= RG_ACTION_CAUGHT;
    if (buttons & XINPUT_GAMEPAD_DPAD_UP) actions |= RG_ACTION_PREVIOUS_PLAYER;
    if (buttons & XINPUT_GAMEPAD_DPAD_DOWN) actions |= RG_ACTION_NEXT_PLAYER;
    if (buttons & XINPUT_GAMEPAD_DPAD_LEFT) actions |= RG_ACTION_MINIGAME_PREVIOUS;
    if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) actions |= RG_ACTION_MINIGAME_NEXT;

    return actions;
}

void rg_controller_init(RoomGameController* controller) {
    controller->previous_buttons = 0;
    controller->controller_index = 0;
}

uint32_t rg_controller_poll(RoomGameController* controller, bool* connected) {
    XINPUT_STATE state = {0};
    DWORD index;

    if (connected) *connected = false;
    if (!load_xinput()) {
        controller->previous_buttons = 0;
        controller->controller_index = -1;
        return RG_ACTION_NONE;
    }

    for (index = 0; index < XUSER_MAX_COUNT; index++) {
        if (xinput_get_state(index, &state) == ERROR_SUCCESS) {
            break;
        }
    }
    if (index == XUSER_MAX_COUNT) {
        controller->previous_buttons = 0;
        controller->controller_index = -1;
        return RG_ACTION_NONE;
    }

    controller->controller_index = (int)index;
    if (connected) *connected = true;

    WORD pressed = (WORD)(state.Gamepad.wButtons & ~controller->previous_buttons);
    controller->previous_buttons = state.Gamepad.wButtons;
    return map_pressed_buttons(pressed);
}

#else

void rg_controller_init(RoomGameController* controller) {
    controller->previous_buttons = 0;
    controller->controller_index = -1;
}

uint32_t rg_controller_poll(RoomGameController* controller, bool* connected) {
    (void)controller;
    if (connected) *connected = false;
    return RG_ACTION_NONE;
}

#endif
