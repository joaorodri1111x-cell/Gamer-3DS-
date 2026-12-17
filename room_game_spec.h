#ifndef ROOM_GAME_SPEC_H
#define ROOM_GAME_SPEC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAX_PLAYERS 2
#define MAX_ROOM_OBJECTS 32
#define BALLOON_FIGHTER_MAX_LIVES 5
#define WII_U_GAMEPAD_UNLOCK_LEVEL 500
#define ROARING_KNIGHT_BOSS_LEVEL 1000

typedef enum {
    GAME_MODE_SNEAK = 0,
    GAME_MODE_CHILL_DAYTIME,
    GAME_MODE_BOSS_ROARING_KNIGHT,
    GAME_MODE_GAME_OVER
} GameMode;

typedef enum {
    DEVICE_3DS = 0,
    DEVICE_WII_U_GAMEPAD
} ActiveDevice;

typedef enum {
    SKIN_3DS_DEFAULT = 0,
    SKIN_3DS_2DS,
    SKIN_3DS_XL,
    SKIN_3DS_COUNT
} Skin3DS;

typedef enum {
    SKIN_GAMEPAD_DEFAULT = 0,
    SKIN_GAMEPAD_AERO_BLUE,
    SKIN_GAMEPAD_RETRO_9VOLT,
    SKIN_GAMEPAD_COUNT
} SkinGamePad;

typedef enum {
    ROOM_ZONE_NONE = 0,
    ROOM_ZONE_LEFT_DOOR,
    ROOM_ZONE_CENTER_WINDOW,
    ROOM_ZONE_RIGHT_TV
} RoomZone;

typedef enum {
    THREAT_NONE = 0,
    THREAT_DOOR_APPROACH,
    THREAT_DOOR_FAKEOUT,
    THREAT_WINDOW_SHADOW,
    THREAT_WINDOW_FAKEOUT,
    THREAT_TV_MOM_EMERGING,
    THREAT_TV_STATIC_FAKEOUT
} RoomThreatType;

typedef enum {
    REWARD_NONE = 0,
    REWARD_SCORE_AND_OBJECT,
    REWARD_BALLOON_FIGHTER_LIFE,
    REWARD_GAMEPAD_PERMANENT_UNLOCK,
    REWARD_GRANDPA_WINDOW_GAMEPAD_PLUS_MOM_LIFE,
    REWARD_COOP_3DS_REVIVE,
    REWARD_COOP_BOTH_MOM_LIFE
} LevelRewardType;

typedef enum {
    KNIGHT_PHASE_NONE = 0,
    KNIGHT_PHASE_SLASH_AND_ROOM_WATCH,
    KNIGHT_PHASE_DARK_FOUNTAIN_PRESSURE,
    KNIGHT_PHASE_FINALE_OVERDRIVE
} RoaringKnightPhase;

typedef struct {
    int id;
    const char* name;
    const char* room_slot;
    bool unlocked;
    bool placed_in_room;
} RoomObjectItem;

typedef struct {
    int player_index;
    bool active;
    bool console_dead;
    bool gamepad_confiscated;
    int mom_lives;
} PlayerRuntime;

typedef struct {
    int level;
    int score;
    int streak;
    int balloon_fighter_lives;
    bool gamepad_unlocked_forever;
    bool wii_u_power_led_on;
    bool tv_screen_on;
    bool tv_evict_button_ready;
    int tv_evict_cooldown_ticks;
    int bosses_defeated;
    RoaringKnightPhase knight_phase;
    int knight_hp;

    GameMode mode;
    ActiveDevice chill_selected_device;
    ActiveDevice active_device;
    Skin3DS skin_3ds;
    SkinGamePad skin_gamepad;

    RoomZone active_zone;
    RoomThreatType active_threat;
    int threat_timer_ticks;
    bool threat_is_fakeout;

    LevelRewardType last_reward_type;
    int last_reward_value;
    int last_unlocked_object_id;
    bool last_boss_triggered_grandpa_rescue;

    int player_count;
    PlayerRuntime players[MAX_PLAYERS];

    RoomObjectItem objects[MAX_ROOM_OBJECTS];
    size_t object_count;
} RoomGameState;

void rg_init(RoomGameState* s, int player_count, bool start_in_chill_mode);
void rg_register_default_objects(RoomGameState* s);

void rg_set_chill_mode(RoomGameState* s, bool enabled);
void rg_chill_choose_device(RoomGameState* s, ActiveDevice device, Skin3DS s3ds, SkinGamePad sgp);
bool rg_set_3ds_skin(RoomGameState* s, Skin3DS skin);
bool rg_set_gamepad_skin(RoomGameState* s, SkinGamePad skin);
bool rg_unlock_and_place_object(RoomGameState* s, int object_id, bool place_now);
bool rg_toggle_place_object(RoomGameState* s, int object_id);

void rg_trigger_room_threat(RoomGameState* s, RoomZone zone, RoomThreatType threat, bool fakeout, int duration_ticks);
bool rg_press_tv_evict_button(RoomGameState* s);
void rg_tick(RoomGameState* s);

void rg_clear_level(RoomGameState* s);
void rg_player_caught(RoomGameState* s, int player_index);
void rg_damage_roaring_knight(RoomGameState* s, int damage);
void rg_defeat_boss(RoomGameState* s, bool is_roaring_knight);
bool rg_any_player_alive(const RoomGameState* s);

#endif
