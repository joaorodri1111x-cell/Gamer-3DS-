#include "room_game_spec.h"

#include <string.h>

static void add_default_obj(RoomGameState* s, int id, const char* name, const char* slot) {
    if (s->object_count >= MAX_ROOM_OBJECTS) return;
    RoomObjectItem* item = &s->objects[s->object_count++];
    item->id = id;
    item->name = name;
    item->room_slot = slot;
    item->unlocked = false;
    item->placed_in_room = false;
}

void rg_register_default_objects(RoomGameState* s) {
    s->object_count = 0;
    add_default_obj(s, 1, "Glowing Wii U Shelf Totem", "right_shelf");
    add_default_obj(s, 2, "Blue Curtain Window Charm", "center_window");
    add_default_obj(s, 3, "Retro 3DS Dock Stand", "desk_corner");
    add_default_obj(s, 4, "Balloon Fighter Red Balloon", "ceiling_corner");
    add_default_obj(s, 5, "Roaring Knight Shard Trophy", "tv_side");
}

static RoomObjectItem* find_object(RoomGameState* s, int object_id) {
    for (size_t i = 0; i < s->object_count; i++) {
        if (s->objects[i].id == object_id) {
            return &s->objects[i];
        }
    }
    return NULL;
}

static void unlock_next_available_object(RoomGameState* s) {
    for (size_t i = 0; i < s->object_count; i++) {
        if (!s->objects[i].unlocked) {
            s->objects[i].unlocked = true;
            s->last_unlocked_object_id = s->objects[i].id;
            return;
        }
    }
    s->last_unlocked_object_id = -1;
}

static void sync_active_device_for_player(RoomGameState* s, int player_idx) {
    if (player_idx < 0 || player_idx >= s->player_count) return;
    PlayerRuntime* p = &s->players[player_idx];

    if (s->gamepad_unlocked_forever && !p->gamepad_confiscated) {
        s->active_device = DEVICE_WII_U_GAMEPAD;
    } else {
        s->active_device = DEVICE_3DS;
    }
}

void rg_init(RoomGameState* s, int player_count, bool start_in_chill_mode) {
    memset(s, 0, sizeof(*s));

    s->level = 1;
    s->score = 0;
    s->streak = 0;
    s->balloon_fighter_lives = 3;
    s->gamepad_unlocked_forever = false;

    s->wii_u_power_led_on = true;
    s->tv_screen_on = false;
    s->tv_evict_button_ready = true;
    s->tv_evict_cooldown_ticks = 0;

    s->bosses_defeated = 0;
    s->knight_phase = KNIGHT_PHASE_NONE;
    s->knight_hp = 0;

    s->chill_selected_device = DEVICE_3DS;
    s->active_device = DEVICE_3DS;
    s->skin_3ds = SKIN_3DS_DEFAULT;
    s->skin_gamepad = SKIN_GAMEPAD_DEFAULT;

    s->active_zone = ROOM_ZONE_NONE;
    s->active_threat = THREAT_NONE;
    s->threat_timer_ticks = 0;
    s->threat_is_fakeout = false;

    s->last_reward_type = REWARD_NONE;
    s->last_reward_value = 0;
    s->last_unlocked_object_id = -1;
    s->last_boss_triggered_grandpa_rescue = false;

    s->player_count = (player_count == 2) ? 2 : 1;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        s->players[i].player_index = i;
        s->players[i].active = (i < s->player_count);
        s->players[i].console_dead = false;
        s->players[i].gamepad_confiscated = false;
        s->players[i].mom_lives = 1;
    }

    rg_register_default_objects(s);
    s->mode = start_in_chill_mode ? GAME_MODE_CHILL_DAYTIME : GAME_MODE_SNEAK;
}

void rg_set_chill_mode(RoomGameState* s, bool enabled) {
    if (s->mode == GAME_MODE_GAME_OVER) return;

    if (enabled) {
        s->mode = GAME_MODE_CHILL_DAYTIME;
        s->active_zone = ROOM_ZONE_NONE;
        s->active_threat = THREAT_NONE;
        s->tv_screen_on = false;
        s->wii_u_power_led_on = true;
    } else {
        s->mode = (s->level >= ROARING_KNIGHT_BOSS_LEVEL) ? GAME_MODE_BOSS_ROARING_KNIGHT : GAME_MODE_SNEAK;
        sync_active_device_for_player(s, 0);
    }
}

void rg_chill_choose_device(RoomGameState* s, ActiveDevice device, Skin3DS s3ds, SkinGamePad sgp) {
    if (s3ds < SKIN_3DS_COUNT) s->skin_3ds = s3ds;
    if (sgp < SKIN_GAMEPAD_COUNT) s->skin_gamepad = sgp;

    if (device == DEVICE_WII_U_GAMEPAD && !s->gamepad_unlocked_forever) {
        s->chill_selected_device = DEVICE_3DS;
        s->active_device = DEVICE_3DS;
        return;
    }

    s->chill_selected_device = device;
    if (s->mode == GAME_MODE_CHILL_DAYTIME) {
        s->active_device = device;
    }
}

bool rg_set_3ds_skin(RoomGameState* s, Skin3DS skin) {
    if (skin < 0 || skin >= SKIN_3DS_COUNT) return false;
    s->skin_3ds = skin;
    return true;
}

bool rg_set_gamepad_skin(RoomGameState* s, SkinGamePad skin) {
    if (skin < 0 || skin >= SKIN_GAMEPAD_COUNT) return false;
    s->skin_gamepad = skin;
    return true;
}

bool rg_unlock_and_place_object(RoomGameState* s, int object_id, bool place_now) {
    RoomObjectItem* item = find_object(s, object_id);
    if (!item) return false;
    item->unlocked = true;
    if (place_now) {
        item->placed_in_room = true;
    }
    return true;
}

bool rg_toggle_place_object(RoomGameState* s, int object_id) {
    RoomObjectItem* item = find_object(s, object_id);
    if (!item || !item->unlocked) return false;
    item->placed_in_room = !item->placed_in_room;
    return true;
}

void rg_trigger_room_threat(RoomGameState* s, RoomZone zone, RoomThreatType threat, bool fakeout, int duration_ticks) {
    if (s->mode == GAME_MODE_CHILL_DAYTIME || s->mode == GAME_MODE_GAME_OVER) return;

    s->active_zone = zone;
    s->active_threat = threat;
    s->threat_is_fakeout = fakeout;
    s->threat_timer_ticks = (duration_ticks > 0) ? duration_ticks : 60;

    if (zone == ROOM_ZONE_RIGHT_TV && (threat == THREAT_TV_MOM_EMERGING || threat == THREAT_TV_STATIC_FAKEOUT)) {
        s->tv_screen_on = true;
    }
}

bool rg_press_tv_evict_button(RoomGameState* s) {
    if (!s->tv_evict_button_ready) return false;
    if (s->mode == GAME_MODE_CHILL_DAYTIME || s->mode == GAME_MODE_GAME_OVER) return false;

    bool tv_threat_present = (s->active_zone == ROOM_ZONE_RIGHT_TV && s->active_threat != THREAT_NONE);
    if (tv_threat_present || s->mode == GAME_MODE_BOSS_ROARING_KNIGHT) {
        if (s->active_zone == ROOM_ZONE_RIGHT_TV) {
            s->active_zone = ROOM_ZONE_NONE;
            s->active_threat = THREAT_NONE;
            s->threat_timer_ticks = 0;
            s->threat_is_fakeout = false;
            s->tv_screen_on = false;
        }
        s->tv_evict_button_ready = false;
        s->tv_evict_cooldown_ticks = 30;
        return true;
    }
    return false;
}

void rg_tick(RoomGameState* s) {
    if (s->tv_evict_cooldown_ticks > 0) {
        s->tv_evict_cooldown_ticks--;
        if (s->tv_evict_cooldown_ticks == 0) {
            s->tv_evict_button_ready = true;
        }
    }

    if (s->mode == GAME_MODE_CHILL_DAYTIME || s->mode == GAME_MODE_GAME_OVER) return;

    if (s->threat_timer_ticks > 0) {
        s->threat_timer_ticks--;
        if (s->threat_timer_ticks == 0) {
            s->active_zone = ROOM_ZONE_NONE;
            s->active_threat = THREAT_NONE;
            s->threat_is_fakeout = false;
            s->tv_screen_on = false;
        }
    }

    if (s->mode == GAME_MODE_BOSS_ROARING_KNIGHT && s->knight_hp > 0) {
        if (s->knight_hp > 666) {
            s->knight_phase = KNIGHT_PHASE_SLASH_AND_ROOM_WATCH;
        } else if (s->knight_hp > 333) {
            s->knight_phase = KNIGHT_PHASE_DARK_FOUNTAIN_PRESSURE;
        } else {
            s->knight_phase = KNIGHT_PHASE_FINALE_OVERDRIVE;
        }
    }
}

void rg_clear_level(RoomGameState* s) {
    if (s->mode == GAME_MODE_CHILL_DAYTIME || s->mode == GAME_MODE_GAME_OVER) return;

    s->level++;
    s->streak++;

    int pts = 100 + (s->level * 10) + (s->streak * 15);
    s->score += pts;
    s->last_reward_type = REWARD_SCORE_AND_OBJECT;
    s->last_reward_value = pts;
    unlock_next_available_object(s);

    if (s->balloon_fighter_lives < BALLOON_FIGHTER_MAX_LIVES && (s->level % 25 == 0)) {
        s->balloon_fighter_lives++;
        s->last_reward_type = REWARD_BALLOON_FIGHTER_LIFE;
        s->last_reward_value = s->balloon_fighter_lives;
    }

    if (s->level >= WII_U_GAMEPAD_UNLOCK_LEVEL && !s->gamepad_unlocked_forever) {
        s->gamepad_unlocked_forever = true;
        s->last_reward_type = REWARD_GAMEPAD_PERMANENT_UNLOCK;
        s->last_reward_value = WII_U_GAMEPAD_UNLOCK_LEVEL;
        sync_active_device_for_player(s, 0);
    }

    if (s->level >= ROARING_KNIGHT_BOSS_LEVEL && s->mode != GAME_MODE_BOSS_ROARING_KNIGHT) {
        s->mode = GAME_MODE_BOSS_ROARING_KNIGHT;
        s->knight_hp = 1000;
        s->knight_phase = KNIGHT_PHASE_SLASH_AND_ROOM_WATCH;
    }
}

void rg_player_caught(RoomGameState* s, int player_index) {
    if (s->mode == GAME_MODE_CHILL_DAYTIME || s->mode == GAME_MODE_GAME_OVER) return;
    if (player_index < 0 || player_index >= s->player_count) return;

    PlayerRuntime* p = &s->players[player_index];
    if (!p->active || p->console_dead) return;

    s->streak = 0;

    if (s->gamepad_unlocked_forever && s->active_device == DEVICE_WII_U_GAMEPAD && !p->gamepad_confiscated) {
        p->gamepad_confiscated = true;
        p->mom_lives--;
        s->active_device = DEVICE_3DS;
    } else {
        p->console_dead = true;
        p->mom_lives--;
    }

    if (p->mom_lives < 0) {
        p->mom_lives = 0;
    }

    if (!rg_any_player_alive(s)) {
        s->mode = GAME_MODE_GAME_OVER;
    }
}

void rg_damage_roaring_knight(RoomGameState* s, int damage) {
    if (s->mode != GAME_MODE_BOSS_ROARING_KNIGHT || s->knight_hp <= 0 || damage <= 0) return;

    s->knight_hp -= damage;
    if (s->knight_hp <= 0) {
        rg_defeat_boss(s, true);
    }
}

void rg_defeat_boss(RoomGameState* s, bool is_roaring_knight) {
    if (s->mode == GAME_MODE_GAME_OVER) return;

    s->bosses_defeated++;
    s->last_boss_triggered_grandpa_rescue = false;

    if (s->balloon_fighter_lives >= BALLOON_FIGHTER_MAX_LIVES) {
        s->last_boss_triggered_grandpa_rescue = true;
        s->players[0].gamepad_confiscated = false;
        if (s->gamepad_unlocked_forever) {
            s->active_device = DEVICE_WII_U_GAMEPAD;
        }
        s->players[0].mom_lives++;
        s->last_reward_type = REWARD_GRANDPA_WINDOW_GAMEPAD_PLUS_MOM_LIFE;
        s->last_reward_value = 1;
    }

    if (s->player_count == 2) {
        if (s->bosses_defeated == 1) {
            for (int i = 0; i < 2; i++) {
                if (s->players[i].console_dead) {
                    s->players[i].console_dead = false;
                    if (s->players[i].mom_lives <= 0) {
                        s->players[i].mom_lives = 1;
                    }
                    s->last_reward_type = REWARD_COOP_3DS_REVIVE;
                    s->last_reward_value = i + 1;
                }
            }
        } else if (s->bosses_defeated >= 2) {
            for (int i = 0; i < 2; i++) {
                s->players[i].active = true;
                s->players[i].console_dead = false;
                s->players[i].mom_lives++;
            }
            s->last_reward_type = REWARD_COOP_BOTH_MOM_LIFE;
            s->last_reward_value = 1;
        }
    }

    if (is_roaring_knight || s->mode == GAME_MODE_BOSS_ROARING_KNIGHT) {
        s->knight_hp = 0;
        s->knight_phase = KNIGHT_PHASE_NONE;
        s->mode = GAME_MODE_SNEAK;
    }
}

bool rg_any_player_alive(const RoomGameState* s) {
    for (int i = 0; i < s->player_count; i++) {
        if (s->players[i].active && !s->players[i].console_dead) {
            return true;
        }
    }
    return false;
}
