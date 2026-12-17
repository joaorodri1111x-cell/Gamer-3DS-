#ifndef ROOM_GAME_CONTROLLER_H
#define ROOM_GAME_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    RG_ACTION_NONE = 0,
    RG_ACTION_QUIT = 1u << 0,
    RG_ACTION_CLEAR_OR_ATTACK = 1u << 1,
    RG_ACTION_EVICT_TV = 1u << 2,
    RG_ACTION_TV_THREAT = 1u << 3,
    RG_ACTION_TOGGLE_MODE = 1u << 4,
    RG_ACTION_DOOR_THREAT = 1u << 5,
    RG_ACTION_WINDOW_THREAT = 1u << 6,
    RG_ACTION_CAUGHT = 1u << 7,
    RG_ACTION_NEXT_PLAYER = 1u << 8,
    RG_ACTION_PREVIOUS_PLAYER = 1u << 9,
    RG_ACTION_DEMO_LEVEL_500 = 1u << 10,
    RG_ACTION_DEMO_LEVEL_1000 = 1u << 11
} RoomGameAction;

typedef struct {
    uint16_t previous_buttons;
    int controller_index;
} RoomGameController;

void rg_controller_init(RoomGameController* controller);
uint32_t rg_controller_poll(RoomGameController* controller, bool* connected);

#endif
