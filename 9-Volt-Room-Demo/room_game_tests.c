#include "room_game_spec.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    RoomGameState game;
    rg_init(&game, 1, false);

    game.level = ROARING_KNIGHT_BOSS_LEVEL - 1;
    rg_clear_level(&game);
    assert(game.mode == GAME_MODE_BOSS_ROARING_KNIGHT);
    assert(game.knight_hp == 1000);

    rg_damage_roaring_knight(&game, 0);
    assert(game.knight_hp == 1000);
    rg_damage_roaring_knight(&game, 900);
    assert(game.knight_hp == 100);
    assert(game.mode == GAME_MODE_BOSS_ROARING_KNIGHT);

    rg_damage_roaring_knight(&game, 100);
    assert(game.knight_hp == 0);
    assert(game.mode == GAME_MODE_SNEAK);
    assert(game.bosses_defeated == 1);

    puts("Room game tests passed.");
    return 0;
}
