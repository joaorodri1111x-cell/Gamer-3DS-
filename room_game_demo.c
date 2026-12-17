#include "room_game_spec.h"

#include <stdio.h>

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
