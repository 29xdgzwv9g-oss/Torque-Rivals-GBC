/* The race: car physics, camera, HUD, laps and placing. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "track.h"
#include "race.h"

Car cars[MAX_CARS];
uint16_t cam_x, cam_y;
uint16_t player_mods;
uint16_t race_frames;
uint8_t  finish_count;
uint8_t  race_rival[3];
uint8_t  race_places[4];

static uint8_t laps_needed;      /* waypoints to pass to finish */
static uint16_t lap_start;
static uint8_t msg_timer;
static uint8_t hud_dirty;
static uint8_t hud_row0[20], hud_row1[20];
static uint8_t wall_sfx_cd;
static uint8_t end_timer;

/* driver stats: speed, armor, handling, ammo */
static const uint8_t driver_stats[NUM_DRIVERS][4] = {
    {3, 3, 3, 3}, {5, 1, 4, 2}, {2, 5, 2, 3}, {3, 2, 3, 4}
};
static const uint8_t driver_color[NUM_DRIVERS] = {0, 1, 2, 3};
static const uint8_t driver_weapon[NUM_DRIVERS][2] = {
    {W_BLASTER, NO_ITEM}, {W_OIL, NO_ITEM}, {W_MINES, NO_ITEM}, {W_EMP, W_BLASTER}
};
static const char weapon_short[NUM_WEAPONS][4] = {"BLS", "MSL", "MNE", "EMP", "OIL", "RLG"};

/* ---------------------------------------------------------------- helpers */
static uint8_t text_tile(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    return (uint8_t)c - 32;
}

static void hud_text(uint8_t *row, uint8_t x, const char *s) {
    while (*s && x < 20) row[x++] = text_tile(*s++);
}

static void hud_num(uint8_t *row, uint8_t x, uint8_t n, uint8_t width) {
    char s[4];
    uint8_t len = num_to_str(s, n);
    while (len < width) { row[x++] = 0; width--; }
    hud_text(row, x, s);
}

static void hud_message(const char *s) {
    uint8_t i;
    for (i = 0; i < 20; i++) hud_row0[i] = 0;
    hud_text(hud_row0, (20 - strlen(s)) >> 1, s);
    msg_timer = 70;
    set_win_tiles(0, 0, 20, 1, hud_row0);
}

static void hud_draw(void) {
    Car *p = &cars[PLAYER];
    uint8_t i, lap, filled, w;
    if (!msg_timer) {
        for (i = 0; i < 20; i++) hud_row0[i] = 0;
        lap = p->passed ? (p->passed - 1) / wp_count + 1 : 1;
        if (lap > track_laps) lap = track_laps;
        hud_text(hud_row0, 0, "L");
        hud_num(hud_row0, 1, lap, 1);
        hud_text(hud_row0, 2, "/");
        hud_num(hud_row0, 3, track_laps, 1);
        hud_text(hud_row0, 5, "P");
        hud_num(hud_row0, 6, p->place, 1);
        w = p->weapon[p->wsel];
        if (w != NO_ITEM) {
            hud_text(hud_row0, 9, weapon_short[w]);
            hud_text(hud_row0, 12, "x");
            hud_num(hud_row0, 13, p->ammo[p->wsel], 2);
        }
        if (run.heat) {
            hud_row0[16] = UI_HEAT;
            hud_num(hud_row0, 17, run.heat, 1);
        }
        set_win_tiles(0, 0, 20, 1, hud_row0);
    }
    /* armor and boost bars */
    hud_row1[0] = text_tile('A');
    filled = p->armor_max ? (uint8_t)(((uint16_t)p->armor * 16 + p->armor_max - 1) / p->armor_max) : 0;
    for (i = 0; i < 8; i++) {
        if (filled >= 2) { hud_row1[1 + i] = UI_BAR_FULL; filled -= 2; }
        else if (filled == 1) { hud_row1[1 + i] = UI_BAR_HALF; filled = 0; }
        else hud_row1[1 + i] = UI_BAR_EMPTY;
    }
    hud_row1[9] = 0;
    hud_row1[10] = text_tile('B');
    filled = (uint8_t)(((uint16_t)p->boost * 16) / p->boost_max);
    for (i = 0; i < 8; i++) {
        if (filled >= 2) { hud_row1[11 + i] = UI_BAR_FULL; filled -= 2; }
        else if (filled == 1) { hud_row1[11 + i] = UI_BAR_HALF; filled = 0; }
        else hud_row1[11 + i] = UI_BAR_EMPTY;
    }
    hud_row1[19] = 0;
    set_win_tiles(0, 1, 20, 1, hud_row1);
}

static void hud_init(void) {
    uint8_t i;
    for (i = 0; i < 20; i++) hud_row0[i] = hud_row1[i] = 0;
    VBK_REG = 1;
    fill_win_rect(0, 0, 20, 2, PAL_UI);
    VBK_REG = 0;
    fill_win_rect(0, 0, 20, 2, 0);
    move_win(7, 128);
    SHOW_WIN;
}

uint8_t car_on_screen(uint8_t i) BANKED {
    int16_t sx = (int16_t)(cars[i].x >> 4) - (int16_t)cam_x;
    int16_t sy = (int16_t)(cars[i].y >> 4) - (int16_t)cam_y;
    return sx > -16 && sx < 176 && sy > -16 && sy < 144;
}

/* ---------------------------------------------------------------- setup */
static void place_car(uint8_t i, uint8_t slot) {
    Car *c = &cars[i];
    c->x = grid_x[slot] << 4;
    c->y = grid_y[slot] << 4;
    c->ang = track_angle;
    c->speed = 0;
    c->vx = c->vy = 0;
}

static void setup_player(void) {
    Car *c = &cars[PLAYER];
    const uint8_t *st = driver_stats[run.driver];
    uint8_t i;
    memset(c, 0, sizeof(Car));
    player_mods = 0;
    for (i = 0; i < MAX_MODS; i++)
        if (run.mods[i] != NO_ITEM) player_mods |= 1u << run.mods[i];
    c->state = CS_RACING;
    c->top = 118 + st[0] * 9 + run.chassis[CH_ENGINE] * 8;
    if (PMOD(MOD_OVERDRIVE)) c->top += 30;
    c->base_top = c->top;
    c->accel = st[0] >= 4 ? 4 : 3;
    c->turn = 2 + st[2] + run.chassis[CH_TIRES];
    c->armor_max = 4 + st[1] * 2 + run.chassis[CH_PLATING] * 2;
    if (PMOD(MOD_PHANTOM)) c->armor_max -= 3;
    c->armor = c->armor_max;
    c->ammo_max = 2 + st[3] * 2 + run.chassis[CH_RACK] * 2;
    c->weapon[0] = run.weapon[0];
    c->weapon[1] = run.weapon[1];
    c->ammo[0] = c->ammo[1] = c->ammo_max >> 1;
    c->boost_max = PMOD(MOD_NITRO) ? 96 : 64;
    c->boost = 32;
    c->ram = (run.driver == DRV_TETSU) || PMOD(MOD_SPIKE);
    c->pal = SPAL_PLAYER;
    gfx_car_palette(SPAL_PLAYER, driver_color[run.driver]);
    place_car(PLAYER, 0);
}

/* ---------------------------------------------------------------- physics */
static int16_t approach(int16_t v, int16_t target, uint8_t shift) {
    int16_t d = target - v;
    if (d > 0) return v + ((d + (1 << shift) - 1) >> shift);
    if (d < 0) return v - (((-d) + (1 << shift) - 1) >> shift);
    return v;
}

static uint8_t blocked(uint16_t x, uint16_t y) {
    uint16_t px = x >> 4, py = y >> 4;
    return surf_at(px - 5, py - 5) == SURF_SOLID || surf_at(px + 5, py - 5) == SURF_SOLID ||
           surf_at(px - 5, py + 5) == SURF_SOLID || surf_at(px + 5, py + 5) == SURF_SOLID;
}

static void car_physics(uint8_t i) {
    Car *c = &cars[i];
    uint8_t in = c->input;
    int16_t top = c->top, tx, ty;
    uint8_t turn = c->turn, drifting = 0, shift = 2, a;
    uint16_t nx, ny, spd;

    c->surf = surf_at(c->x >> 4, c->y >> 4);
    if (c->surf == SURF_SLOW) top >>= 1;
    else if (c->surf == SURF_ROUGH) top -= top >> 2;
    if (c->emp) { top -= top >> 2; c->emp--; }
    if (c->boost_t) { top += top >> 1; c->boost_t--; }

    if (c->spin) {
        c->spin--;
        c->ang += 18;
        in = 0;
        shift = 4;
    }

    /* steering */
    spd = c->speed < 0 ? -c->speed : c->speed;
    if ((in & J_DOWN) && (in & (J_LEFT | J_RIGHT)) && c->speed > (top >> 1)) {
        drifting = 1;
        shift = 4;
        turn += turn >> 1;
    }
    if (spd < 16) turn >>= 2;
    else if (spd < 48) turn >>= 1;
    if (in & J_LEFT) c->ang -= turn;
    if (in & J_RIGHT) c->ang += turn;

    /* throttle and brakes */
    if (in & J_A) {
        if (c->speed < top) c->speed += c->accel;
    } else if ((in & J_DOWN) && !drifting && !(i == PLAYER && PMOD(MOD_OVERDRIVE))) {
        if (c->speed > 0) c->speed -= 6;
        else if (c->speed > -(top >> 2)) c->speed -= 2;
    } else {
        if (c->speed > 0) c->speed--;
        else if (c->speed < 0) c->speed++;
    }
    if (drifting) {
        c->speed--;
        if (i == PLAYER && run.driver == DRV_RIN && c->boost < c->boost_max) c->boost++;
    }
    if (c->boost_t && c->speed < top) c->speed += 6;
    if (c->speed > top) c->speed -= 3;

    /* boost */
    if ((in & J_UP) && !(c->prev_input & J_UP) && c->boost >= BOOST_COST && !c->boost_t && !c->emp) {
        c->boost -= BOOST_COST;
        c->boost_t = 50;
        if (i == PLAYER) sfx(SFX_BOOST);
    }
    if ((frame_count & 15) == 0 && c->boost < c->boost_max) c->boost++;

    /* surfaces */
    if (c->surf == SURF_BOOST && c->boost_t < 20) {
        c->boost_t = 30;
        if (i == PLAYER) sfx(SFX_BOOST);
    } else if (c->surf == SURF_HAZARD && (frame_count & 15) == 0) {
        if (i == PLAYER) sfx(SFX_ZAP);
        damage_car(i, 1, NO_CAR);
    }

    /* velocity eases toward the heading; less grip while drifting */
    a = c->ang >> 3;
    tx = (sin32[a] * c->speed) >> 8;
    ty = -((sin32[a + 8] * c->speed) >> 8);
    c->vx = approach(c->vx, tx, shift);
    c->vy = approach(c->vy, ty, shift);

    /* move one axis at a time so cars slide along walls */
    nx = c->x + c->vx;
    if (blocked(nx, c->y)) {
        if (i == PLAYER && !wall_sfx_cd && spd > 60) { sfx(SFX_WALL); wall_sfx_cd = 12; }
        c->vx = -(c->vx >> 1);
        c->speed -= c->speed >> 2;
    } else {
        c->x = nx;
    }
    ny = c->y + c->vy;
    if (blocked(c->x, ny)) {
        if (i == PLAYER && !wall_sfx_cd && spd > 60) { sfx(SFX_WALL); wall_sfx_cd = 12; }
        c->vy = -(c->vy >> 1);
        c->speed -= c->speed >> 2;
    } else {
        c->y = ny;
    }
    c->prev_input = c->input;
}

/* ---------------------------------------------------------------- camera + drawing */
static void update_camera(void) {
    int16_t cx = (int16_t)(cars[PLAYER].x >> 4) - 80;
    int16_t cy = (int16_t)(cars[PLAYER].y >> 4) - 64;
    int16_t maxx = (int16_t)track_w * 16 - 160;
    int16_t maxy = (int16_t)track_h * 16 - 128;
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    if (cx > maxx) cx = maxx;
    if (cy > maxy) cy = maxy;
    cam_x = cx;
    cam_y = cy;
    track_scroll(cam_x, cam_y);
    scx_shadow = (uint8_t)cam_x;
    scy_shadow = (uint8_t)cam_y;
}

static void draw_car(uint8_t i) {
    Car *c = &cars[i];
    uint8_t s = i * 2, d, f, prop, base, t1, t2;
    int16_t sx, sy;
    if (c->state == CS_OFF || (c->invuln && (frame_count & 2))) {
        move_sprite(s, 0, 0);
        move_sprite(s + 1, 0, 0);
        return;
    }
    sx = (int16_t)(c->x >> 4) - (int16_t)cam_x;
    sy = (int16_t)(c->y >> 4) - (int16_t)cam_y;
    if (sx < -8 || sx > 168 || sy < -8 || sy > 136) {
        move_sprite(s, 0, 0);
        move_sprite(s + 1, 0, 0);
        return;
    }
    if (c->state == CS_WRECKED) {
        base = CELL_TILE((c->timer & 8) ? CELL_BOOM1 : CELL_BOOM2);
        prop = SPAL_FX;
        t1 = base; t2 = base + 2;
    } else {
        d = ((c->ang + 8) >> 4) & 15;   /* 16 directions */
        prop = c->pal;
        if (d <= 4) { f = d; }
        else if (d <= 8) { f = 8 - d; prop |= S_FLIPY; }
        else if (d < 12) { f = d - 8; prop |= S_FLIPX | S_FLIPY; }
        else { f = 16 - d; prop |= S_FLIPX; }
        base = CELL_TILE((i == ENF ? CELL_ENFORCER : CELL_CAR) + f);
        if (prop & S_FLIPX) { t1 = base + 2; t2 = base; }
        else { t1 = base; t2 = base + 2; }
    }
    set_sprite_tile(s, t1);
    set_sprite_tile(s + 1, t2);
    set_sprite_prop(s, prop);
    set_sprite_prop(s + 1, prop);
    move_sprite(s, sx, sy + 8);
    move_sprite(s + 1, sx + 8, sy + 8);
}

/* ---------------------------------------------------------------- the race */
void race_run(uint8_t track) BANKED {
    uint8_t i;
    uint8_t district = track >> 1;
    if (district > 4) district = 4;

    screen_off();
    cls();
    gfx_load_race(district);
    track_load(track);
    memset(cars, 0, sizeof(cars));
    setup_player();
    laps_needed = track_laps * wp_count + 1;
    finish_count = 0;
    race_frames = 0;
    msg_timer = 0;
    end_timer = 0;
    update_camera();
    track_draw_all(cam_x, cam_y);
    SCX_REG = scx_shadow;
    SCY_REG = scy_shadow;
    hud_init();
    hud_split = 1;
    for (i = 0; i < MAX_CARS; i++) draw_car(i);
    hud_draw();
    screen_on();
    music_play(track == FINAL_RACE ? SONG_BOSS : SONG_RACE);

    for (;;) {
        frame();
        race_frames++;
        if (wall_sfx_cd) wall_sfx_cd--;
        cars[PLAYER].input = joy;
        if (joy_pressed & J_START) break;
        car_physics(PLAYER);
        update_camera();
        for (i = 0; i < MAX_CARS; i++) draw_car(i);
        if (msg_timer) msg_timer--;
        hud_draw();
    }

    hud_split = 0;
    HIDE_WIN;
    hide_all_sprites();
    music_stop();
}
