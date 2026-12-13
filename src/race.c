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
static uint8_t race_song;

static uint8_t blocked(uint16_t x, uint16_t y);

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

static uint8_t hud_prev0[20], hud_prev1[20];

static void hud_message(const char *s) {
    uint8_t i;
    for (i = 0; i < 20; i++) hud_row0[i] = 0;
    hud_text(hud_row0, (20 - strlen(s)) >> 1, s);
    msg_timer = 70;
    memcpy(hud_prev0, hud_row0, 20);
    set_win_tiles(0, 0, 20, 1, hud_row0);
}

static void hud_put(uint8_t row, uint8_t *buf, uint8_t *prev) {
    if (!memcmp(buf, prev, 20)) return;
    memcpy(prev, buf, 20);
    set_win_tiles(0, row, 20, 1, buf);
}

/* Rebuilds one HUD row per frame and only uploads rows that changed. */
static void hud_draw(uint8_t row) {
    Car *p = &cars[PLAYER];
    uint8_t i, lap, filled, w;
    if (!row) {
        if (msg_timer) return;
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
        hud_put(0, hud_row0, hud_prev0);
        return;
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
    hud_put(1, hud_row1, hud_prev1);
}

static void hud_init(void) {
    uint8_t i;
    for (i = 0; i < 20; i++) hud_row0[i] = hud_row1[i] = hud_prev0[i] = hud_prev1[i] = 0;
    VBK_REG = 1;
    fill_win_rect(0, 0, 20, 2, PAL_UI);
    VBK_REG = 0;
    fill_win_rect(0, 0, 20, 2, 0);
    move_win(7, 128);
    SHOW_WIN;
}

uint8_t car_on_screen(uint8_t i) BANKED {
    int16_t sx = (int16_t)cars[i].px - (int16_t)cam_x;
    int16_t sy = (int16_t)cars[i].py - (int16_t)cam_y;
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

static void setup_rival(uint8_t i, uint8_t id) {
    Car *c = &cars[i];
    RivalStats rs;
    rival_stats(id, &rs);
    c->state = CS_RACING;
    c->top = c->base_top = 124 + run.race * 3 + rs.speed + (run.hard ? 10 : 0);
    c->accel = 3;
    c->turn = 6;
    c->armor_max = c->armor = 6 + (run.race >> 1) + rs.armor;
    c->weapon[0] = rs.weapon;
    c->weapon[1] = NO_ITEM;
    c->ammo_max = 6;
    c->ammo[0] = 3;
    c->boost_max = 64;
    c->boost = 32;
    c->aggr = 4 + run.race * 2 + rs.aggr + (run.hard ? 8 : 0);
    c->ram = (id == RIVAL_ZERO);
    c->pal = i;
    gfx_car_palette(i, rs.color);
    place_car(i, i);
}

static void setup_enforcer(void) {
    Car *c = &cars[ENF];
    uint8_t hunter = race_enforcer == 2;
    c->state = CS_RACING;
    c->top = c->base_top = cars[PLAYER].base_top - (hunter ? 0 : 6);
    c->accel = 4;
    c->turn = 6;
    c->armor_max = c->armor = hunter ? 20 : 12;
    c->weapon[0] = W_BLASTER;
    c->weapon[1] = NO_ITEM;
    c->ammo_max = 99;
    c->ammo[0] = 99;
    c->boost_max = 64;
    c->aggr = hunter ? 40 : 24;
    c->ram = 1;
    c->pal = SPAL_ENFORCER;
    place_car(ENF, 4);
}

void car_respawn(uint8_t i) BANKED {
    Car *c = &cars[i];
    uint8_t last = c->next_wp ? c->next_wp - 1 : wp_count - 1;
    c->x = wp_x[last] << 4;
    c->y = wp_y[last] << 4;
    c->ang = angle_to(wp_x[c->next_wp] - wp_x[last], wp_y[c->next_wp] - wp_y[last]);
    c->speed = 0;
    c->vx = c->vy = 0;
    c->spin = c->emp = c->boost_t = 0;
    c->armor = c->armor_max;
    c->invuln = 90;
    c->stuck = 0;
    if (c->state != CS_FINISHED) c->state = CS_RACING;
}

static int16_t iabs(int16_t v) { return v < 0 ? -v : v; }

static uint16_t wp_dist(uint8_t i) {
    Car *c = &cars[i];
    return iabs((int16_t)c->px - wp_x[c->next_wp]) + iabs((int16_t)c->py - wp_y[c->next_wp]);
}

static void lap_done(void) {
    Car *p = &cars[PLAYER];
    uint16_t t = race_frames - lap_start;
    uint8_t lap = p->passed / wp_count + 1;
    if (!race_best_lap || t < race_best_lap) race_best_lap = t;
    lap_start = race_frames;
    if (PMOD(MOD_AUTOREPAIR)) {
        p->armor += 3;
        if (p->armor > p->armor_max) p->armor = p->armor_max;
    }
    p->ghost_used = 0;
    if (lap < track_laps) {
        char m[6] = "LAP 0";
        m[4] = '0' + lap;
        hud_message(m);
        sfx(SFX_LAP);
    }
    else if (lap == track_laps) { hud_message("FINAL LAP!"); sfx(SFX_LAP); }
}

static void check_progress(uint8_t i) {
    Car *c = &cars[i];
    if (c->state == CS_WRECKED || c->state == CS_OFF) return;
    if (iabs((int16_t)c->px - wp_x[c->next_wp]) >= WP_RADIUS) return;
    if (iabs((int16_t)c->py - wp_y[c->next_wp]) >= WP_RADIUS) return;
    if (c->next_wp == 0) {
        if (!c->passed && i == PLAYER) lap_start = race_frames;
        else if (i == PLAYER && c->state == CS_RACING) lap_done();
    }
    c->passed++;
    c->next_wp = c->next_wp + 1 < wp_count ? c->next_wp + 1 : 0;
    if (i != ENF && c->state == CS_RACING && c->passed >= laps_needed) {
        c->state = CS_FINISHED;
        c->finish = ++finish_count;
    }
}

static uint8_t ahead(uint8_t j, uint8_t i) {
    Car *a = &cars[j], *b = &cars[i];
    if (a->finish && b->finish) return a->finish < b->finish;
    if (a->finish) return 1;
    if (b->finish) return 0;
    if (a->passed != b->passed) return a->passed > b->passed;
    return wp_dist(j) < wp_dist(i);
}

static void sync_pixels(void) {
    uint8_t i;
    Car *c = cars;
    for (i = 0; i < MAX_CARS; i++, c++) {
        c->px = c->x >> 4;
        c->py = c->y >> 4;
    }
}

static void update_places(void) {
    uint8_t i, j;
    for (i = 0; i < 4; i++) {
        cars[i].place = 1;
        for (j = 0; j < 4; j++)
            if (j != i && ahead(j, i)) cars[i].place++;
    }
}

static uint8_t solid_car(uint8_t i) {
    return cars[i].state == CS_RACING || cars[i].state == CS_FINISHED;
}

static void bump(Car *a, Car *b, uint8_t ia, uint8_t ib) {
    if (a->ram && !a->ram_cd && b->state == CS_RACING) {
        damage_car(ib, 2, ia);
        a->ram_cd = 30;
    }
}

static void collide_cars(void) {
    uint8_t i, j;
    int16_t dx, dy, t;
    Car *a, *b;
    for (i = 0; i < MAX_CARS; i++) {
        if (!solid_car(i)) continue;
        if (i == PLAYER && PMOD(MOD_PHANTOM)) continue;
        a = &cars[i];
        for (j = i + 1; j < MAX_CARS; j++) {
            if (!solid_car(j)) continue;
            b = &cars[j];
            dx = (int16_t)(a->x - b->x);
            dy = (int16_t)(a->y - b->y);
            if (iabs(dx) >= 12 * 16 || iabs(dy) >= 12 * 16) continue;
            if (iabs(dx) > iabs(dy)) {
                t = dx > 0 ? 24 : -24;
                if (!blocked(a->x + t, a->y)) a->x += t;
                if (!blocked(b->x - t, b->y)) b->x -= t;
                t = a->vx; a->vx = b->vx; b->vx = t;
            } else {
                t = dy > 0 ? 24 : -24;
                if (!blocked(a->x, a->y + t)) a->y += t;
                if (!blocked(b->x, b->y - t)) b->y -= t;
                t = a->vy; a->vy = b->vy; b->vy = t;
            }
            a->speed -= a->speed >> 3;
            b->speed -= b->speed >> 3;
            bump(a, b, i, j);
            bump(b, a, j, i);
            if (i == PLAYER && !a->bump_cd) { sfx(SFX_WALL); a->bump_cd = 15; }
        }
    }
}

static void tick_timers(uint8_t i) {
    Car *c = &cars[i];
    if (c->invuln) c->invuln--;
    if (c->cooldown) c->cooldown--;
    if (c->ram_cd) c->ram_cd--;
    if (c->bump_cd) c->bump_cd--;
    if (c->state == CS_WRECKED && !--c->timer) {
        if (i == ENF) c->state = CS_OFF;
        else car_respawn(i);
    }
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

/* Only the two corners on the side the car is moving toward can hit a wall. */
static uint8_t blocked_x(uint16_t x, uint16_t y, int16_t dir) {
    uint16_t px = (x >> 4) + (dir > 0 ? 5 : -5), py = y >> 4;
    return surf_at(px, py - 5) == SURF_SOLID || surf_at(px, py + 5) == SURF_SOLID;
}

static uint8_t blocked_y(uint16_t x, uint16_t y, int16_t dir) {
    uint16_t px = x >> 4, py = (y >> 4) + (dir > 0 ? 5 : -5);
    return surf_at(px - 5, py) == SURF_SOLID || surf_at(px + 5, py) == SURF_SOLID;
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
    if (c->vx && blocked_x(nx, c->y, c->vx)) {
        if (i == PLAYER && !wall_sfx_cd && spd > 60) { sfx(SFX_WALL); wall_sfx_cd = 12; }
        c->vx = -(c->vx >> 1);
        c->speed -= c->speed >> 2;
    } else {
        c->x = nx;
    }
    ny = c->y + c->vy;
    if (c->vy && blocked_y(c->x, ny, c->vy)) {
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
    int16_t cx = (int16_t)cars[PLAYER].px - 80;
    int16_t cy = (int16_t)cars[PLAYER].py - 64;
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
    sx = (int16_t)c->px - (int16_t)cam_x;
    sy = (int16_t)c->py - (int16_t)cam_y;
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
static void draw_all(void) {
    uint8_t i;
    for (i = 0; i < MAX_CARS; i++) draw_car(i);
}

static void countdown(void) {
    static const char * const steps[4] = {"3", "2", "1", "GO!"};
    uint8_t s, f;
    for (s = 0; s < 4; s++) {
        hud_message(steps[s]);
        sfx(s < 3 ? SFX_BEEP : SFX_GO);
        if (s == 3) break;
        for (f = 0; f < 40; f++) frame();
    }
}

/* Returns 1 if the player chose to retire. */
static uint8_t pause_menu(void) {
    hud_message("PAUSED  SEL:RETIRE");
    music_stop();
    for (;;) {
        frame();
        if (joy_pressed & J_START) break;
        if (joy_pressed & J_SELECT) return 1;
    }
    msg_timer = 0;
    music_play(race_song);
    return 0;
}

#ifdef PROF
uint16_t prof_t[8];
static uint8_t prof_f, prof_ly;
#define PM(k) do { uint8_t ly_ = LY_REG >= 144 ? LY_REG - 144 : LY_REG + 10, f_ = (uint8_t)sys_time; \
    prof_t[k] += (uint8_t)(f_ - prof_f) * 154 + ly_ - prof_ly; prof_f = f_; prof_ly = ly_; } while (0)
#else
#define PM(k)
#endif

void race_run(uint8_t track) BANKED {
    uint8_t i, rivals_done, tick, step, pressed;
    uint8_t district = track >> 1;
    Car *p = &cars[PLAYER];
    Car *c;
    int16_t delta, dy;
    if (district > 4) district = 4;

    screen_off();
    cls();
    gfx_load_race(district);
    track_load(track);
    memset(cars, 0, sizeof(cars));
    setup_player();
    for (i = 0; i < 3; i++) setup_rival(i + 1, race_rival[i]);
    if (race_enforcer) setup_enforcer();
    weapons_reset();
    sync_pixels();
    laps_needed = track_laps * wp_count + 1;
    finish_count = 0;
    race_frames = 0;
    lap_start = 0;
    msg_timer = 0;
    end_timer = 0;
    race_place = 4;
    race_kills = race_wrecked = race_enforcer_down = race_retired = 0;
    race_bounty = 0;
    race_best_lap = 0;
    update_places();
    update_camera();
    track_draw_all(cam_x, cam_y);
    SCX_REG = scx_shadow;
    SCY_REG = scy_shadow;
    hud_init();
    hud_split = 1;
    draw_all();
    hud_draw(0);
    hud_draw(1);
    screen_on();
    race_song = track == FINAL_RACE ? SONG_BOSS : SONG_RACE;
    music_play(race_song);
    countdown();

    tick = (uint8_t)sys_time;
    step = 0;
    for (;;) {
        PM(7);
        /* fixed 30 steps per second; game logic counts steps in frame_count */
        pressed = 0;
        do {
            frame();
            pressed |= joy_pressed;
        } while ((uint8_t)((uint8_t)sys_time - tick) < 2);
        joy_pressed = pressed;
        race_frames += (uint8_t)((uint8_t)sys_time - tick);
        tick = (uint8_t)sys_time;
        frame_count = ++step;
        PM(0);
        if (!(frame_count & 7)) gfx_race_anim(district, frame_count >> 3);
        if (wall_sfx_cd) wall_sfx_cd--;

        /* input */
        if (p->state == CS_FINISHED) {
            ai_update(PLAYER);
#ifdef AUTOPILOT
        } else if (!(joy & J_SELECT)) {
            ai_update(PLAYER);
            if ((p->input & J_B) && p->state == CS_RACING) fire_weapon(PLAYER);
#endif
        } else {
            if ((joy_pressed & J_START) && !end_timer) {
                if (pause_menu()) { race_retired = 1; break; }
            }
            p->input = joy;
            if ((joy_pressed & J_SELECT) && p->weapon[1] != NO_ITEM) p->wsel ^= 1;
            if ((joy_pressed & J_B) && p->state == CS_RACING) fire_weapon(PLAYER);
        }
        for (i = 1; i < MAX_CARS; i++) {
            c = &cars[i];
            if (c->state != CS_RACING && c->state != CS_FINISHED) continue;
            ai_update(i);
            if ((c->input & J_B) && c->state == CS_RACING) fire_weapon(i);
            /* rubber band: rivals far ahead ease off, rivals far behind push harder */
            if (i != ENF) {
                delta = (int16_t)p->passed - c->passed;
                if (delta >= 2) c->top = c->base_top + 14;
                else if (delta <= -2) c->top = c->base_top - 12;
                else c->top = c->base_top;
            } else {
                delta = (int16_t)c->px - (int16_t)p->px;
                if (delta < 0) delta = -delta;
                dy = (int16_t)c->py - (int16_t)p->py;
                if (dy < 0) dy = -dy;
                c->top = delta + dy > 120 ? c->base_top + 28 : c->base_top;
            }
        }

        PM(1);
        /* simulate */
        for (i = 0; i < MAX_CARS; i++) {
            tick_timers(i);
            if (cars[i].state == CS_RACING || cars[i].state == CS_FINISHED) car_physics(i);
            check_progress(i);
        }
        PM(2);
        collide_cars();
        sync_pixels();
        PM(3);
        weapons_update();
        PM(4);
        if ((frame_count & 7) == 0) update_places();
        PM(5);

        /* draw */
        update_camera();
        PM(6);
        draw_all();
        if (msg_timer) msg_timer--;
        hud_draw(frame_count & 1);

        /* end of race */
        if (end_timer) {
            if (!--end_timer) break;
        } else if (p->state == CS_FINISHED) {
            char m[12] = "FINISHED P0";
            m[10] = '0' + p->finish;
            hud_message(m);
            msg_timer = 200;
            sfx(SFX_GO);
            end_timer = 90;
        } else {
            rivals_done = 0;
            for (i = 1; i < 4; i++)
                if (cars[i].state == CS_FINISHED) rivals_done++;
            if (rivals_done == 3) {
                hud_message("RIVALS FINISHED");
                msg_timer = 200;
                end_timer = 75;
            }
        }
    }

    update_places();
    for (i = 0; i < 4; i++) race_places[i] = cars[i].place;
    race_place = race_retired ? 4 : p->place;
    if (race_retired) {
        for (i = 1; i < 4; i++)
            if (race_places[i] > p->place) race_places[i]--;
        race_places[PLAYER] = 4;
    }

    hud_split = 0;
    HIDE_WIN;
    hide_all_sprites();
    music_stop();
}
