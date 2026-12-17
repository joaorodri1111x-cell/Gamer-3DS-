#include "room_game_spec.h"
#include "room_game_controller.h"

#include <stdio.h>

#ifdef _WIN32

#include <conio.h>
#include <ctype.h>
#include <windows.h>

static uint32_t keyboard_action(int key) {
    switch (tolower((unsigned char)key)) {
        case 'q': return RG_ACTION_QUIT;
        case 'c': return RG_ACTION_CLEAR_OR_ATTACK;
        case 'e': return RG_ACTION_EVICT_TV;
        case 't': return RG_ACTION_TV_THREAT;
        case 'm': return RG_ACTION_TOGGLE_MODE;
        case 'd': return RG_ACTION_DOOR_THREAT;
        case 'w': return RG_ACTION_WINDOW_THREAT;
        case 'p': return RG_ACTION_CAUGHT;
        case '1': return RG_ACTION_PREVIOUS_PLAYER;
        case '2': return RG_ACTION_NEXT_PLAYER;
        case '5': return RG_ACTION_DEMO_LEVEL_500;
        case '0': return RG_ACTION_DEMO_LEVEL_1000;
        default: return RG_ACTION_NONE;
    }
}

static void print_status(const RoomGameState* game, int selected_player, bool controller_connected) {
    const char* mode = "Sneak";
    if (game->mode == GAME_MODE_CHILL_DAYTIME) mode = "Daytime Chill";
    if (game->mode == GAME_MODE_BOSS_ROARING_KNIGHT) mode = "Roaring Knight";
    if (game->mode == GAME_MODE_GAME_OVER) mode = "Game Over";

    printf("\nLevel %d | Score %d | Mode: %s | Active player: %d | Xbox controller: %s\n",
           game->level, game->score, mode, selected_player + 1,
           controller_connected ? "connected" : "not connected");
    printf("Threat: %d | TV: %s | Knight HP: %d | Player 1 lives: %d | Player 2 lives: %d\n",
           game->active_threat, game->tv_screen_on ? "on" : "off", game->knight_hp,
           game->players[0].mom_lives, game->players[1].mom_lives);
}

static void demo_level_500(RoomGameState* game) {
    if (game->mode == GAME_MODE_GAME_OVER) return;
    game->mode = GAME_MODE_SNEAK;
    game->level = WII_U_GAMEPAD_UNLOCK_LEVEL - 1;
    rg_clear_level(game);
}

static void demo_level_1000(RoomGameState* game) {
    if (game->mode == GAME_MODE_GAME_OVER) return;
    game->mode = GAME_MODE_SNEAK;
    game->level = ROARING_KNIGHT_BOSS_LEVEL - 1;
    rg_clear_level(game);
}

static bool handle_actions(RoomGameState* game, int* selected_player, uint32_t actions) {
    if (actions & RG_ACTION_QUIT) return false;

    if (actions & RG_ACTION_PREVIOUS_PLAYER) {
        *selected_player = (*selected_player + game->player_count - 1) % game->player_count;
    }
    if (actions & RG_ACTION_NEXT_PLAYER) {
        *selected_player = (*selected_player + 1) % game->player_count;
    }
    if (actions & RG_ACTION_DEMO_LEVEL_500) demo_level_500(game);
    if (actions & RG_ACTION_DEMO_LEVEL_1000) demo_level_1000(game);
    if (actions & RG_ACTION_TOGGLE_MODE) {
        rg_set_chill_mode(game, game->mode != GAME_MODE_CHILL_DAYTIME);
    }
    if (actions & RG_ACTION_DOOR_THREAT) {
        rg_trigger_room_threat(game, ROOM_ZONE_LEFT_DOOR, THREAT_DOOR_APPROACH, false, 120);
    }
    if (actions & RG_ACTION_WINDOW_THREAT) {
        rg_trigger_room_threat(game, ROOM_ZONE_CENTER_WINDOW, THREAT_WINDOW_SHADOW, false, 120);
    }
    if (actions & RG_ACTION_TV_THREAT) {
        rg_trigger_room_threat(game, ROOM_ZONE_RIGHT_TV, THREAT_TV_MOM_EMERGING, false, 120);
    }
    if (actions & RG_ACTION_EVICT_TV) {
        printf("TV eviction: %s\n", rg_press_tv_evict_button(game) ? "success" : "not available");
    }
    if (actions & RG_ACTION_CAUGHT) {
        rg_player_caught(game, *selected_player);
    }
    if (actions & RG_ACTION_CLEAR_OR_ATTACK) {
        if (game->mode == GAME_MODE_BOSS_ROARING_KNIGHT) {
            rg_damage_roaring_knight(game, 100);
        } else {
            rg_clear_level(game);
        }
    }

    return true;
}

int main(void) {
    RoomGameState game;
    RoomGameController controller;
    int selected_player = 0;
    bool running = true;
    bool connected = false;
    bool previous_connection_state = false;

    rg_init(&game, 2, false);
    rg_controller_init(&controller);

    puts("9-Volt's Room - interactive Xbox controller demo");
    puts("Xbox: A clear/attack, B evict TV, X TV threat, Y chill mode");
    puts("      LB door threat, RB window threat, Start catch player");
    puts("      D-pad up/down select player, left demo level 500, right demo level 1000");
    puts("Keyboard: C clear/attack, E evict, T TV threat, M chill, D door, W window");
    puts("          P catch, 1/2 select player, 5 level 500, 0 level 1000, Q quit");
    print_status(&game, selected_player, connected);

    while (running) {
        uint32_t actions = rg_controller_poll(&controller, &connected);
        while (_kbhit()) {
            actions |= keyboard_action(_getch());
        }

        if (connected != previous_connection_state) {
            previous_connection_state = connected;
            printf("\nXbox controller %s.\n", connected ? "connected" : "disconnected");
        }
        if (actions != RG_ACTION_NONE) {
            running = handle_actions(&game, &selected_player, actions);
            print_status(&game, selected_player, connected);
        }

        rg_tick(&game);
        Sleep(16);
    }

    puts("\nDemo closed.");
    return 0;
}

#else

int main(void) {
    RoomGameState game;
    rg_init(&game, 2, false);

    rg_set_3ds_skin(&game, SKIN_3DS_XL);
    rg_clear_level(&game);
    printf("Level %d | Score %d | Wii U LED: %s\n",
           game.level, game.score, game.wii_u_power_led_on ? "ON" : "OFF");

    rg_trigger_room_threat(&game, ROOM_ZONE_RIGHT_TV, THREAT_TV_MOM_EMERGING, false, 45);
    printf("TV Evict Success: %s\n", rg_press_tv_evict_button(&game) ? "YES" : "NO");

    rg_player_caught(&game, 1);
    printf("P1 3DS Dead: %s | P2 3DS Dead: %s\n",
           game.players[0].console_dead ? "YES" : "NO",
           game.players[1].console_dead ? "YES" : "NO");

    game.balloon_fighter_lives = BALLOON_FIGHTER_MAX_LIVES;
    rg_defeat_boss(&game, false);
    printf("After Boss 1 -> P2 3DS Dead: %s | Grandpa Rescue: %s | P1 Mom Lives: %d\n",
           game.players[1].console_dead ? "YES" : "NO",
           game.last_boss_triggered_grandpa_rescue ? "YES" : "NO",
           game.players[0].mom_lives);

    game.level = 499;
    rg_clear_level(&game);
    printf("Level %d -> GamePad Unlocked Forever: %s\n",
           game.level, game.gamepad_unlocked_forever ? "YES" : "NO");

    game.level = 999;
    rg_clear_level(&game);
    printf("Level %d -> Mode == Roaring Knight Boss: %s\n",
           game.level, (game.mode == GAME_MODE_BOSS_ROARING_KNIGHT) ? "YES" : "NO");

    rg_set_chill_mode(&game, true);
    rg_chill_choose_device(&game, DEVICE_WII_U_GAMEPAD, SKIN_3DS_2DS, SKIN_GAMEPAD_RETRO_9VOLT);
    printf("Chill Mode Active: %s | Device: %s | Wii U LED: %s\n",
           (game.mode == GAME_MODE_CHILL_DAYTIME) ? "YES" : "NO",
           (game.active_device == DEVICE_WII_U_GAMEPAD) ? "Wii U GamePad" : "3DS",
           game.wii_u_power_led_on ? "ON" : "OFF");

    return 0;
}

#endif
