#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include "room_game_controller.h"
#include "room_game_spec.h"

#include <stdio.h>
#include <string.h>

#define APP_W 1360
#define APP_H 860
#define SIDEBAR_W 340
#define MAX_HIT_TARGETS 20
#define MINIGAME_COUNT 4

typedef struct {
    RECT bounds;
    uint32_t action;
} HitTarget;

static RoomGameState game;
static RoomGameController controller;
static int selected_player;
static int selected_minigame;
static bool controller_connected;
static bool previous_controller_connected;
static HitTarget hit_targets[MAX_HIT_TARGETS];
static int hit_target_count;
static HFONT font_title;
static HFONT font_heading;
static HFONT font_small;
static HFONT font_button;
static HFONT font_mini;

static const char* const minigame_names[MINIGAME_COUNT] = {
    "NIGHT WATCH", "TV EVICTION", "BALLOON RUN", "KNIGHT DUEL"
};
static const char* const minigame_icons[MINIGAME_COUNT] = {"NW", "TV", "BF", "RK"};
static const char* const minigame_descriptions[MINIGAME_COUNT] = {
    "Keep watch for Mom's approach",
    "Evict Mom before she gets in",
    "Stay airborne and survive",
    "Face the Level 1000 boss"
};
static const COLORREF minigame_colors[MINIGAME_COUNT] = {
    RGB(217, 153, 89), RGB(202, 112, 137), RGB(103, 180, 218), RGB(174, 123, 213)
};

static COLORREF color(unsigned char r, unsigned char g, unsigned char b) {
    return RGB(r, g, b);
}

static void fill(HDC dc, int x, int y, int w, int h, COLORREF shade) {
    RECT bounds = {x, y, x + w, y + h};
    HBRUSH brush = CreateSolidBrush(shade);
    FillRect(dc, &bounds, brush);
    DeleteObject(brush);
}

static void rounded(HDC dc, int x, int y, int w, int h, int radius, COLORREF shade) {
    HBRUSH brush = CreateSolidBrush(shade);
    HPEN pen = CreatePen(PS_SOLID, 1, shade);
    HGDIOBJ old_brush = SelectObject(dc, brush);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    RoundRect(dc, x, y, x + w, y + h, radius, radius);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void outline(HDC dc, int x, int y, int w, int h, COLORREF shade, int thickness) {
    HPEN pen = CreatePen(PS_SOLID, thickness, shade);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    HGDIOBJ old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    Rectangle(dc, x, y, x + w, y + h);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(pen);
}

static void line(HDC dc, int x1, int y1, int x2, int y2, COLORREF shade, int thickness) {
    HPEN pen = CreatePen(PS_SOLID, thickness, shade);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
    SelectObject(dc, old_pen);
    DeleteObject(pen);
}

static void draw_text(HDC dc, const char* value, int x, int y, int w, int h,
                      COLORREF shade, HFONT font, UINT align) {
    RECT bounds = {x, y, x + w, y + h};
    HGDIOBJ old_font = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, shade);
    DrawTextA(dc, value, -1, &bounds, align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, old_font);
}

static void add_target(int x, int y, int w, int h, uint32_t action) {
    if (hit_target_count >= MAX_HIT_TARGETS) return;
    hit_targets[hit_target_count].bounds = (RECT){x, y, x + w, y + h};
    hit_targets[hit_target_count].action = action;
    hit_target_count++;
}

static void draw_button(HDC dc, int x, int y, int w, int h, const char* label,
                       const char* hint, uint32_t action, COLORREF accent, bool enabled) {
    COLORREF background = enabled ? color(39, 48, 66) : color(31, 37, 51);
    rounded(dc, x, y, w, h, 12, background);
    fill(dc, x + 1, y + 9, 4, h - 18, accent);
    draw_text(dc, label, x + 14, y + 4, w - 24, 21,
              enabled ? color(242, 245, 251) : color(112, 121, 139), font_button, DT_LEFT);
    draw_text(dc, hint, x + 14, y + 25, w - 24, 18,
              color(148, 160, 181), font_small, DT_LEFT);
    add_target(x, y, w, h, action);
}

static const char* mode_name(void) {
    if (game.mode == GAME_MODE_CHILL_DAYTIME) return "DAYTIME CHILL";
    if (game.mode == GAME_MODE_BOSS_ROARING_KNIGHT) return "BOSS ENCOUNTER";
    if (game.mode == GAME_MODE_GAME_OVER) return "GAME OVER";
    return "NIGHT SNEAK";
}

static const char* active_device_name(void) {
    return game.active_device == DEVICE_WII_U_GAMEPAD ? "Wii U GamePad" : "Nintendo 3DS";
}

static void draw_window(HDC dc, int x, int y, int w, int h) {
    fill(dc, x, y, w, h, color(24, 40, 62));
    fill(dc, x + 8, y + 8, w - 16, h - 16,
         game.mode == GAME_MODE_CHILL_DAYTIME ? color(104, 161, 197) : color(18, 30, 52));

    if (game.mode == GAME_MODE_CHILL_DAYTIME) {
        rounded(dc, x + w - 54, y + 18, 34, 34, 18, color(255, 218, 120));
    } else {
        rounded(dc, x + w - 54, y + 18, 24, 24, 14, color(212, 224, 232));
        fill(dc, x + w - 44, y + 12, 24, 28, color(30, 45, 70));
    }

    fill(dc, x + 12, y + h - 70, 32, 54, color(28, 57, 55));
    fill(dc, x + 44, y + h - 84, 28, 68, color(31, 66, 57));
    fill(dc, x + 84, y + h - 62, 42, 46, color(36, 62, 58));
    if (game.active_zone == ROOM_ZONE_CENTER_WINDOW &&
        game.active_threat == THREAT_WINDOW_SHADOW) {
        rounded(dc, x + w / 2 - 22, y + h / 2 - 35, 44, 80, 18, color(9, 13, 23));
        rounded(dc, x + w / 2 - 34, y + h / 2 - 55, 68, 34, 26, color(9, 13, 23));
    }

    outline(dc, x, y, w, h, color(112, 134, 154), 3);
    line(dc, x + w / 2, y + 3, x + w / 2, y + h - 3, color(179, 193, 205), 3);
    line(dc, x + 4, y + h / 2, x + w - 4, y + h / 2, color(179, 193, 205), 3);
    fill(dc, x - 12, y - 10, 14, h + 18, color(40, 55, 78));
    fill(dc, x + w - 2, y - 10, 14, h + 18, color(40, 55, 78));
    draw_text(dc, "BLUE CURTAINS", x + 4, y + h + 8, w - 8, 18,
              color(177, 190, 211), font_small, DT_CENTER);
}

static void draw_door(HDC dc, int x, int y, int w, int h) {
    fill(dc, x - 12, y - 12, w + 24, h + 24, color(54, 46, 41));
    fill(dc, x, y, w, h, color(91, 64, 48));
    outline(dc, x, y, w, h, color(156, 119, 88), 4);
    outline(dc, x + 13, y + 16, w - 26, h / 2 - 20, color(126, 91, 66), 2);
    outline(dc, x + 13, y + h / 2 + 5, w - 26, h / 2 - 20, color(126, 91, 66), 2);
    rounded(dc, x + w - 24, y + h / 2 - 5, 10, 10, 5, color(241, 195, 106));
    if (game.active_zone == ROOM_ZONE_LEFT_DOOR) {
        fill(dc, x - 12, y + h - 30, w + 24, 30, color(248, 183, 91));
        draw_text(dc, "FOOTSTEPS!", x - 18, y - 30, w + 36, 24,
                  color(255, 212, 125), font_button, DT_CENTER);
    }
}

static void draw_tv_and_shelf(HDC dc, int x, int y, int w, int h) {
    fill(dc, x - 14, y + h - 68, w + 28, 18, color(86, 62, 49));
    fill(dc, x - 6, y + h - 50, 10, 50, color(64, 48, 41));
    fill(dc, x + w - 4, y + h - 50, 10, 50, color(64, 48, 41));

    rounded(dc, x, y, w, h, 14, color(23, 26, 33));
    rounded(dc, x + 9, y + 9, w - 18, h - 24, 9,
            game.tv_screen_on ? color(112, 69, 84) : color(8, 11, 18));
    if (game.active_zone == ROOM_ZONE_RIGHT_TV && game.tv_screen_on) {
        rounded(dc, x + w / 2 - 25, y + 26, 50, 68, 24, color(21, 17, 26));
        rounded(dc, x + w / 2 - 37, y + 14, 74, 36, 26, color(21, 17, 26));
        draw_text(dc, "MOM!", x + 8, y + h - 42, w - 16, 20,
                  color(255, 211, 157), font_button, DT_CENTER);
    } else if (game.active_zone == ROOM_ZONE_RIGHT_TV && game.threat_is_fakeout) {
        draw_text(dc, "STATIC", x + 8, y + h / 2 - 10, w - 16, 20,
                  color(147, 168, 183), font_small, DT_CENTER);
    }
    fill(dc, x + w / 2 - 34, y + h - 12, 68, 8, color(57, 60, 67));
    fill(dc, x + w / 2 - 12, y + h + 10, 24, 8, color(76, 80, 87));
    rounded(dc, x + w - 23, y + h - 13, 7, 7, 4, color(100, 235, 155));
    draw_text(dc, "WII U  •  POWER ON", x - 4, y + h + 18, w + 8, 18,
              color(153, 222, 177), font_small, DT_CENTER);
}

static void draw_gamepad(HDC dc, int room_width, int floor_y) {
    int x = room_width / 2 - 145;
    int y = floor_y - 181;
    int screen_x = x + 43;
    int screen_y = y + 13;
    int screen_w = 204;
    int screen_h = 124;

    rounded(dc, x, y, 290, 178, 30, color(61, 69, 82));
    outline(dc, x, y, 290, 178, color(126, 137, 153), 2);
    rounded(dc, screen_x, screen_y, screen_w, screen_h, 8, color(10, 15, 25));
    fill(dc, screen_x + 5, screen_y + 5, screen_w - 10, screen_h - 10, color(27, 38, 55));
    draw_text(dc, "MINIGAMES", screen_x + 10, screen_y + 5, 116, 15,
              color(232, 239, 251), font_mini, DT_LEFT);
    draw_text(dc, game.gamepad_unlocked_forever ? "READY" : "LV 500",
              screen_x + screen_w - 62, screen_y + 5, 52, 15,
              game.gamepad_unlocked_forever ? color(121, 218, 164) : color(236, 187, 111),
              font_mini, DT_RIGHT);

    for (int i = 0; i < MINIGAME_COUNT; i++) {
        int col = i % 2;
        int row = i / 2;
        int card_x = screen_x + 7 + col * 96;
        int card_y = screen_y + 23 + row * 39;
        bool selected = i == selected_minigame;
        rounded(dc, card_x, card_y, 91, 35, 6,
                selected ? color(56, 68, 87) : color(36, 47, 66));
        if (selected) outline(dc, card_x, card_y, 91, 35, minigame_colors[i], 2);
        rounded(dc, card_x + 4, card_y + 5, 25, 25, 6, minigame_colors[i]);
        draw_text(dc, minigame_icons[i], card_x + 4, card_y + 5, 25, 25,
                  color(18, 24, 34), font_mini, DT_CENTER);
        draw_text(dc, minigame_names[i], card_x + 33, card_y + 3, 54, 29,
                  color(236, 240, 247), font_mini, DT_LEFT);
        add_target(card_x, card_y, 91, 35, (uint32_t)(RG_ACTION_MINIGAME_0 << i));
    }

    draw_text(dc, minigame_descriptions[selected_minigame],
              screen_x + 7, screen_y + 102, screen_w - 14, 14,
              color(157, 177, 201), font_mini, DT_CENTER);

    rounded(dc, x + 14, y + 111, 21, 21, 11, color(39, 46, 58));
    rounded(dc, x + 18, y + 115, 13, 13, 7, color(91, 103, 121));
    fill(dc, x + 17, y + 143, 23, 5, color(39, 46, 58));
    fill(dc, x + 26, y + 134, 5, 23, color(39, 46, 58));
    rounded(dc, x + 253, y + 110, 17, 17, 9, color(108, 167, 229));
    rounded(dc, x + 270, y + 127, 17, 17, 9, color(229, 115, 116));
    rounded(dc, x + 253, y + 144, 17, 17, 9, color(117, 204, 148));
    rounded(dc, x + 236, y + 127, 17, 17, 9, color(227, 194, 110));
    rounded(dc, x + 125, y + 148, 40, 12, 5, color(43, 51, 65));
    draw_text(dc, "WII U GAMEPAD", x + 91, y + 159, 108, 14,
              color(202, 211, 225), font_mini, DT_CENTER);
}

static void draw_room(HDC dc, int width, int height) {
    int room_width = width - SIDEBAR_W;
    int floor_y = height - 108;
    int door_x = 58;
    int door_y = 212;
    int door_w = room_width / 8;
    int door_h = floor_y - door_y - 10;
    int window_w = room_width / 3;
    int window_h = height / 3;
    int window_x = room_width / 2 - window_w / 2;
    int window_y = 166;
    int tv_w = room_width / 5;
    int tv_h = tv_w * 2 / 3;
    int tv_x = room_width - tv_w - 48;
    int tv_y = 258;

    fill(dc, 0, 0, room_width, height, color(25, 34, 39));
    for (int stripe_x = 0; stripe_x < room_width; stripe_x += 98) {
        fill(dc, stripe_x, 0, 5, floor_y, color(33, 44, 48));
    }

    fill(dc, 0, 0, room_width, 112, color(17, 24, 32));
    draw_text(dc, "9-VOLT'S ROOM", 32, 27, 280, 35,
              color(242, 231, 207), font_title, DT_LEFT);
    draw_text(dc, game.mode == GAME_MODE_CHILL_DAYTIME
                  ? "DAYLIGHT HANGOUT  /  SAFE TO RELAX"
                  : "LATE NIGHT  /  KEEP AN EYE ON EVERYTHING",
              35, 68, room_width - 70, 22,
              game.mode == GAME_MODE_CHILL_DAYTIME ? color(172, 219, 228) : color(236, 166, 115),
              font_small, DT_LEFT);
    fill(dc, 0, 112, room_width, 5, color(73, 82, 80));

    draw_door(dc, door_x, door_y, door_w, door_h);
    draw_window(dc, window_x, window_y, window_w, window_h);
    draw_tv_and_shelf(dc, tv_x, tv_y, tv_w, tv_h);

    fill(dc, 0, floor_y, room_width, height - floor_y, color(57, 45, 39));
    for (int plank = 0; plank < room_width; plank += 152) {
        line(dc, plank, floor_y + 34, plank + 90, height, color(76, 59, 49), 2);
        line(dc, plank + 2, floor_y + 55, plank + 145, floor_y + 55, color(76, 59, 49), 2);
    }

    rounded(dc, room_width / 2 - 90, floor_y + 4, 180, 39, 10, color(88, 65, 51));
    draw_text(dc, "GAMING DESK", room_width / 2 - 84, floor_y + 9, 168, 28,
              color(226, 198, 155), font_small, DT_CENTER);
    draw_gamepad(dc, room_width, floor_y);
    draw_text(dc, "THE DOOR", door_x - 8, floor_y + 15, door_w + 16, 18,
              color(202, 189, 169), font_small, DT_CENTER);

    if (game.mode == GAME_MODE_BOSS_ROARING_KNIGHT) {
        rounded(dc, room_width / 2 - 100, 122, 200, 30, 12, color(92, 44, 62));
        draw_text(dc, "ROARING KNIGHT", room_width / 2 - 94, 125, 188, 23,
                  color(255, 223, 225), font_button, DT_CENTER);
    }
}

static void draw_sidebar(HDC dc, int width, int height) {
    int x = width - SIDEBAR_W;
    int inner_x = x + 20;
    int inner_w = SIDEBAR_W - 40;
    int row_y = 172;
    int button_y = 425;
    int gap = 9;
    int button_h = 47;
    int button_w = (inner_w - gap) / 2;

    fill(dc, x, 0, SIDEBAR_W, height, color(19, 24, 36));
    fill(dc, x, 0, 1, height, color(65, 75, 96));
    draw_text(dc, "ROOM CONTROL", inner_x, 28, inner_w, 28,
              color(230, 235, 246), font_heading, DT_LEFT);
    draw_text(dc, mode_name(), inner_x, 62, inner_w, 22,
              game.mode == GAME_MODE_CHILL_DAYTIME ? color(131, 215, 187) : color(255, 185, 128),
              font_small, DT_LEFT);

    rounded(dc, inner_x, 98, inner_w, 61, 13, color(33, 41, 58));
    draw_text(dc, "LEVEL", inner_x + 14, 105, 70, 18,
              color(147, 161, 186), font_small, DT_LEFT);
    char stats[80];
    snprintf(stats, sizeof(stats), "%d", game.level);
    draw_text(dc, stats, inner_x + 14, 121, 88, 31,
              color(255, 226, 166), font_heading, DT_LEFT);
    snprintf(stats, sizeof(stats), "%d  SCORE", game.score);
    draw_text(dc, stats, inner_x + 111, 121, inner_w - 123, 27,
              color(215, 222, 237), font_button, DT_RIGHT);

    draw_text(dc, "YOUR GEAR", inner_x, row_y, inner_w, 18,
              color(142, 155, 179), font_small, DT_LEFT);
    rounded(dc, inner_x, row_y + 24, inner_w, 50, 11, color(33, 41, 58));
    draw_text(dc, active_device_name(), inner_x + 13, row_y + 28, inner_w - 26, 23,
              color(219, 231, 249), font_button, DT_LEFT);
    snprintf(stats, sizeof(stats), "%s  |  BF lives %d/%d",
             game.gamepad_unlocked_forever ? "GAMEPAD UNLOCKED" : "3DS SHELL",
             game.balloon_fighter_lives, BALLOON_FIGHTER_MAX_LIVES);
    draw_text(dc, stats, inner_x + 13, row_y + 51, inner_w - 25, 18,
              color(151, 169, 197), font_small, DT_LEFT);

    draw_text(dc, "PLAYERS", inner_x, row_y + 88, inner_w, 18,
              color(142, 155, 179), font_small, DT_LEFT);
    for (int i = 0; i < game.player_count; i++) {
        int card_y = row_y + 111 + i * 36;
        COLORREF card = i == selected_player ? color(49, 65, 88) : color(30, 37, 52);
        rounded(dc, inner_x, card_y, inner_w, 30, 8, card);
        snprintf(stats, sizeof(stats), "P%d   %d life%s%s",
                 i + 1, game.players[i].mom_lives,
                 game.players[i].mom_lives == 1 ? "" : "s",
                 game.players[i].console_dead ? "  /  CONSOLE DOWN" : "");
        draw_text(dc, stats, inner_x + 10, card_y + 3, inner_w - 20, 23,
                  game.players[i].console_dead ? color(240, 136, 129) : color(219, 227, 241),
                  font_small, DT_LEFT);
    }

    if (game.mode == GAME_MODE_BOSS_ROARING_KNIGHT) {
        rounded(dc, inner_x, row_y + 194, inner_w, 42, 9, color(49, 34, 51));
        fill(dc, inner_x + 9, row_y + 224, inner_w - 18, 5, color(77, 54, 67));
        int hp_w = (inner_w - 18) * game.knight_hp / 1000;
        if (hp_w > 0) fill(dc, inner_x + 9, row_y + 224, hp_w, 5, color(241, 88, 112));
        snprintf(stats, sizeof(stats), "KNIGHT  %d / 1000 HP", game.knight_hp);
        draw_text(dc, stats, inner_x + 10, row_y + 198, inner_w - 20, 21,
                  color(255, 191, 199), font_small, DT_LEFT);
    }

    draw_text(dc, "QUICK ACTIONS", inner_x, button_y - 26, inner_w, 18,
              color(142, 155, 179), font_small, DT_LEFT);
    int left = inner_x;
    int right = inner_x + button_w + gap;
    draw_button(dc, left, button_y, button_w, button_h, "CLEAR / ATTACK", "A   |   C",
                RG_ACTION_CLEAR_OR_ATTACK, color(239, 177, 88), true);
    draw_button(dc, right, button_y, button_w, button_h, "EVICT MOM", "B   |   E",
                RG_ACTION_EVICT_TV, color(108, 198, 153), game.tv_evict_button_ready);
    draw_button(dc, left, button_y + 56, button_w, button_h, "DOOR CHECK", "LB   |   D",
                RG_ACTION_DOOR_THREAT, color(219, 151, 92), true);
    draw_button(dc, right, button_y + 56, button_w, button_h, "WINDOW", "RB   |   W",
                RG_ACTION_WINDOW_THREAT, color(107, 174, 218), true);
    draw_button(dc, left, button_y + 112, button_w, button_h, "TV THREAT", "X   |   T",
                RG_ACTION_TV_THREAT, color(206, 118, 148), true);
    draw_button(dc, right, button_y + 112, button_w, button_h, "CAUGHT", "START   |   P",
                RG_ACTION_CAUGHT, color(221, 100, 103), true);
    draw_button(dc, left, button_y + 168, button_w, button_h, "CHILL / SNEAK", "Y   |   M",
                RG_ACTION_TOGGLE_MODE, color(105, 194, 169), true);
    draw_button(dc, right, button_y + 168, button_w, button_h, "LEVEL 500", "D-PAD LEFT   |   5",
                RG_ACTION_DEMO_LEVEL_500, color(131, 153, 220), true);
    draw_button(dc, left, button_y + 224, inner_w, button_h, "SUMMON THE ROARING KNIGHT",
                "D-PAD RIGHT   |   0", RG_ACTION_DEMO_LEVEL_1000, color(193, 111, 158), true);

    int footer_y = height - 41;
    draw_text(dc, controller_connected ? "XBOX CONTROLLER CONNECTED" : "MOUSE + KEYBOARD READY",
              inner_x, footer_y, inner_w, 17,
              controller_connected ? color(125, 222, 166) : color(145, 159, 184),
              font_small, DT_CENTER);
}

static void draw_scene(HDC dc, int width, int height) {
    hit_target_count = 0;
    fill(dc, 0, 0, width, height, color(14, 18, 27));
    draw_room(dc, width, height);
    draw_sidebar(dc, width, height);
}

static uint32_t key_action(WPARAM key) {
    switch (key) {
        case VK_ESCAPE: return RG_ACTION_QUIT;
        case 'C': return RG_ACTION_CLEAR_OR_ATTACK;
        case 'E': return RG_ACTION_EVICT_TV;
        case 'T': return RG_ACTION_TV_THREAT;
        case 'M': return RG_ACTION_TOGGLE_MODE;
        case 'D': return RG_ACTION_DOOR_THREAT;
        case 'W': return RG_ACTION_WINDOW_THREAT;
        case 'P': return RG_ACTION_CAUGHT;
        case '1': return RG_ACTION_PREVIOUS_PLAYER;
        case '2': return RG_ACTION_NEXT_PLAYER;
        case '5': return RG_ACTION_DEMO_LEVEL_500;
        case '0': return RG_ACTION_DEMO_LEVEL_1000;
        case VK_LEFT: return RG_ACTION_MINIGAME_PREVIOUS;
        case VK_RIGHT: return RG_ACTION_MINIGAME_NEXT;
        default: return RG_ACTION_NONE;
    }
}

static void set_demo_level(int level) {
    if (game.mode == GAME_MODE_GAME_OVER) return;
    game.mode = GAME_MODE_SNEAK;
    game.level = level - 1;
    rg_clear_level(&game);
}

static void apply_action(uint32_t action) {
    if (action & RG_ACTION_MINIGAME_PREVIOUS) {
        selected_minigame = (selected_minigame + MINIGAME_COUNT - 1) % MINIGAME_COUNT;
    }
    if (action & RG_ACTION_MINIGAME_NEXT) {
        selected_minigame = (selected_minigame + 1) % MINIGAME_COUNT;
    }
    for (int i = 0; i < MINIGAME_COUNT; i++) {
        if (action & (uint32_t)(RG_ACTION_MINIGAME_0 << i)) {
            selected_minigame = i;
        }
    }
    if (action & RG_ACTION_PREVIOUS_PLAYER) {
        selected_player = (selected_player + game.player_count - 1) % game.player_count;
    }
    if (action & RG_ACTION_NEXT_PLAYER) {
        selected_player = (selected_player + 1) % game.player_count;
    }
    if (action & RG_ACTION_DEMO_LEVEL_500) set_demo_level(WII_U_GAMEPAD_UNLOCK_LEVEL);
    if (action & RG_ACTION_DEMO_LEVEL_1000) set_demo_level(ROARING_KNIGHT_BOSS_LEVEL);
    if (action & RG_ACTION_TOGGLE_MODE) {
        rg_set_chill_mode(&game, game.mode != GAME_MODE_CHILL_DAYTIME);
    }
    if (action & RG_ACTION_DOOR_THREAT) {
        rg_trigger_room_threat(&game, ROOM_ZONE_LEFT_DOOR, THREAT_DOOR_APPROACH, false, 120);
    }
    if (action & RG_ACTION_WINDOW_THREAT) {
        rg_trigger_room_threat(&game, ROOM_ZONE_CENTER_WINDOW, THREAT_WINDOW_SHADOW, false, 120);
    }
    if (action & RG_ACTION_TV_THREAT) {
        rg_trigger_room_threat(&game, ROOM_ZONE_RIGHT_TV, THREAT_TV_MOM_EMERGING, false, 120);
    }
    if (action & RG_ACTION_EVICT_TV) rg_press_tv_evict_button(&game);
    if (action & RG_ACTION_CAUGHT) rg_player_caught(&game, selected_player);
    if (action & RG_ACTION_CLEAR_OR_ATTACK) {
        if (game.mode == GAME_MODE_BOSS_ROARING_KNIGHT) {
            rg_damage_roaring_knight(&game, 100);
        } else {
            rg_clear_level(&game);
        }
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_CREATE:
            SetTimer(window, 1, 50, NULL);
            return 0;

        case WM_GETMINMAXINFO: {
            MINMAXINFO* limits = (MINMAXINFO*)lparam;
            limits->ptMinTrackSize.x = 1100;
            limits->ptMinTrackSize.y = 720;
            return 0;
        }

        case WM_TIMER: {
            uint32_t action = rg_controller_poll(&controller, &controller_connected);
            if (controller_connected != previous_controller_connected) {
                previous_controller_connected = controller_connected;
                InvalidateRect(window, NULL, FALSE);
            }
            if (action & RG_ACTION_QUIT) {
                DestroyWindow(window);
                return 0;
            }
            if (action != RG_ACTION_NONE) {
                apply_action(action);
                InvalidateRect(window, NULL, FALSE);
            }
            rg_tick(&game);
            InvalidateRect(window, NULL, FALSE);
            return 0;
        }

        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE) {
                DestroyWindow(window);
                return 0;
            }
            apply_action(key_action(wparam));
            InvalidateRect(window, NULL, FALSE);
            return 0;

        case WM_LBUTTONUP: {
            POINT point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
            for (int i = 0; i < hit_target_count; i++) {
                if (PtInRect(&hit_targets[i].bounds, point)) {
                    apply_action(hit_targets[i].action);
                    InvalidateRect(window, NULL, FALSE);
                    break;
                }
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(window, &paint);
            RECT client;
            GetClientRect(window, &client);
            int width = client.right - client.left;
            int height = client.bottom - client.top;
            HDC buffer = CreateCompatibleDC(dc);
            HBITMAP bitmap = CreateCompatibleBitmap(dc, width, height);
            HGDIOBJ old_bitmap = SelectObject(buffer, bitmap);
            draw_scene(buffer, width, height);
            BitBlt(dc, 0, 0, width, height, buffer, 0, 0, SRCCOPY);
            SelectObject(buffer, old_bitmap);
            DeleteObject(bitmap);
            DeleteDC(buffer);
            EndPaint(window, &paint);
            return 0;
        }

        case WM_DESTROY:
            KillTimer(window, 1);
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcA(window, message, wparam, lparam);
    }
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show_command) {
    (void)previous;
    (void)command_line;
    rg_init(&game, 2, false);
    rg_controller_init(&controller);

    font_title = CreateFontA(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    font_heading = CreateFontA(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    font_small = CreateFontA(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    font_button = CreateFontA(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    font_mini = CreateFontA(10, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                            DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    WNDCLASSA window_class = {0};
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursor(NULL, IDC_ARROW);
    window_class.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    window_class.lpszClassName = "NineVoltRoomDemo";
    window_class.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    if (!RegisterClassA(&window_class)) return 1;

    RECT bounds = {0, 0, APP_W, APP_H};
    AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE);
    HWND window = CreateWindowExA(0, window_class.lpszClassName,
                                  "9-Volt's Room - Interactive Game Demo",
                                  WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                  bounds.right - bounds.left, bounds.bottom - bounds.top,
                                  NULL, NULL, instance, NULL);
    if (!window) return 1;

    ShowWindow(window, show_command);
    UpdateWindow(window);

    MSG message;
    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    DeleteObject(font_title);
    DeleteObject(font_heading);
    DeleteObject(font_small);
    DeleteObject(font_button);
    DeleteObject(font_mini);
    return (int)message.wParam;
}
