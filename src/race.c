/* The race: car physics, camera, HUD, laps and placing. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "track.h"
#include "race.h"
#include "shop.h"
#include "story.h"
#include "screens.h"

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
static uint8_t last_passed, last_place, last_front, last_rear, last_armor, last_boost;
static uint8_t hud_row0[20], hud_row1[20];
uint8_t shake, hitstop, kill_victim;
uint8_t drift_need, slide_chain, slide_window, slide_event, lucky_event;
uint8_t tire_level;
uint8_t race_heat, heat_call, siren, enf_ahead, fair_cd, sable_ally;
static uint8_t last_heat, lonely;
static uint16_t enf_time;
static uint8_t wrong_ticks, pulse, snap_camera;
static int8_t look_x, look_y;
static uint8_t end_timer;
static uint8_t race_song;
static uint8_t dare_told;
static uint8_t message_pal;      /* the top line holds a message in this color, or 0xFF */

static uint8_t blocked(uint16_t x, uint16_t y);

#define DUEL_SURGE 40             /* steps of turbo for both, as long as one press */
#define DUEL_CLOSE 80             /* pixels, either way: about as far as you can see */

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

/* The flames at the end of the status line are gold. A message is all one color. */
static void hud_colors(uint8_t pal, uint8_t flames) {
    VBK_REG = 1;
    fill_win_rect(0, 0, 17, 1, pal);
    fill_win_rect(17, 0, 3, 1, flames);
    VBK_REG = 0;
}

static void hud_say(const char *s, uint8_t pal) {
    uint8_t i;
    if (message_pal != pal) hud_colors(pal, pal);
    message_pal = pal;
    for (i = 0; i < 20; i++) hud_row0[i] = 0;
    hud_text(hud_row0, (20 - strlen(s)) >> 1, s);
    msg_timer = 40;
    last_place = 0;
    memcpy(hud_prev0, hud_row0, 20);
    set_win_tiles(0, 0, 20, 1, hud_row0);
}

static void hud_message(const char *s) { hud_say(s, PAL_UI); }

static void hud_put(uint8_t row, uint8_t *buf, uint8_t *prev) {
    if (!memcmp(buf, prev, 20)) return;
    memcpy(prev, buf, 20);
    set_win_tiles(0, row, 20, 1, buf);
}

/* Rebuilds one HUD row per frame and only uploads rows that changed. */
static void hud_draw(uint8_t row) {
    static const char * const places[] = { "1ST", "2ND", "3RD", "4TH" };
    Car *p = &cars[PLAYER];
    uint8_t i, lap, filled;
    if (!row) {
        if (wrong_ticks >= 15 && (frame_count & 8)) {
            last_place = 0;
            memset(hud_row0, 0, 20);
            hud_text(hud_row0, 5, "WRONG WAY!");
            hud_put(0, hud_row0, hud_prev0);
            return;
        }
        if (msg_timer) return;
        if (last_passed == p->passed && last_place == p->place && last_heat == race_heat &&
            last_front == p->ammo[FRONT] && last_rear == p->ammo[REAR]) return;
        last_passed = p->passed;
        last_place = p->place;
        last_front = p->ammo[FRONT];
        last_rear = p->ammo[REAR];
        last_heat = race_heat;
        for (i = 0; i < 20; i++) hud_row0[i] = 0;
        lap = p->passed ? (p->passed - 1) / wp_count + 1 : 1;
        if (lap > track_laps) lap = track_laps;
        /* L1/3 2ND B12 D12 and the flames */
        hud_text(hud_row0, 0, "L");
        hud_num(hud_row0, 1, lap, 1);
        hud_text(hud_row0, 2, "/");
        hud_num(hud_row0, 3, track_laps, 1);
        hud_text(hud_row0, 5, places[p->place - 1]);
        hud_text(hud_row0, 9, "B");
        hud_num(hud_row0, 10, p->ammo[FRONT], 1);
        hud_text(hud_row0, 13, "D");
        hud_num(hud_row0, 14, p->ammo[REAR], 1);
        for (i = 0; i < race_heat; i++) hud_row0[17 + i] = UI_HEAT;
        if (message_pal != NO_ITEM) { hud_colors(PAL_UI, PAL_PIT); message_pal = NO_ITEM; }
        hud_put(0, hud_row0, hud_prev0);
        return;
    }
    if (last_armor == p->armor && last_boost == p->boost) return;
    /* Signal the threshold once, without animation or extra OAM. */
    if (last_armor == 255 || (last_boost >= BOOST_COST) != (p->boost >= BOOST_COST)) {
        VBK_REG = 1;
        fill_win_rect(10, 1, 9, 1, p->boost >= BOOST_COST ? PAL_PIT : PAL_UI);
        VBK_REG = 0;
    }
    last_armor = p->armor;
    last_boost = p->boost;
    /* armor and boost bars */
    hud_row1[0] = text_tile('A');
    filled = p->armor_max ? (uint8_t)(((uint16_t)p->armor * 16 + p->armor_max - 1) / p->armor_max) : 0;
    for (i = 0; i < 8; i++) {
        if (filled >= 2) { hud_row1[1 + i] = UI_BAR_FULL; filled -= 2; }
        else if (filled == 1) { hud_row1[1 + i] = UI_BAR_HALF; filled = 0; }
        else hud_row1[1 + i] = UI_BAR_EMPTY;
    }
    hud_row1[9] = 0;
    hud_row1[10] = text_tile('T');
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
    last_place = 0;
    last_armor = 255;
    for (i = 0; i < 20; i++) hud_row0[i] = hud_row1[i] = hud_prev0[i] = hud_prev1[i] = 0;
    VBK_REG = 1;
    fill_win_rect(0, 1, 20, 1, PAL_UI);
    VBK_REG = 0;
    hud_colors(PAL_UI, PAL_PIT);
    message_pal = NO_ITEM;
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
    const RideStats *st = &rides[run.ride];
    uint8_t i;
    memset(c, 0, sizeof(Car));
    player_mods = 0;
    for (i = 0; i < MAX_MODS; i++)
        if (run.mods[i] != NO_ITEM) player_mods |= 1u << run.mods[i];
    c->state = CS_RACING;
    c->top = CAR_BASE_SPEED + st->speed * CAR_SPEED_STEP + run.tune[CH_ENGINE] * CAR_ENGINE_STEP;
    if (PMOD(MOD_OVERDRIVE)) c->top += MODS_OVERDRIVE_SPEED;
    if (class_count(CLASS_SPEED) >= 2) c->top += MODS_SET_SPEED;
    c->base_top = c->top;
    c->accel = CAR_ACCELERATION + (st->speed >= 4);
    c->turn = 2 + st->handling ;
    tire_level = run.tune[CH_TIRES];
    c->armor_max = player_armor();
    c->armor = c->armor_max;
    c->ammo_max = CAR_BASE_AMMO + st->ammo * CAR_AMMO_STEP + run.tune[CH_RACK] * CAR_RACK_STEP;
    c->weapon[0] = run.weapon[0];
    c->weapon[1] = run.weapon[1];
    c->ammo[0] = c->ammo[1] = c->ammo_max;
    c->aggr = 42;
    c->boost_max = PMOD(MOD_NITRO) ? MODS_NITRO_CAPACITY : 64;
    c->boost = 32;
    c->ram = (run.ride == RIDE_BRUTE ? PERKS_BRUTE_RAM : 0) + (PMOD(MOD_SPIKE) ? MODS_SPIKE_DAMAGE : 0);
    drift_need = run.ride == RIDE_STILETTO ? PERKS_STILETTO_CHARGE : CAR_DRIFT_CHARGE;
    c->pal = SPAL_PLAYER;
    gfx_load_body(PLAYER, run.ride);
    gfx_car_palette(SPAL_PLAYER, ride_color(run.ride));
    place_car(PLAYER, 0);
}

static void setup_rival(uint8_t i, uint8_t id) {
    static const uint8_t bodies[NUM_RIVALS] = {
        BODY_WEDGE, BODY_TRUCK, BODY_VOLT, BODY_COUPE, BODY_WEDGE, BODY_ZERO
    };
    Car *c = &cars[i];
    RivalStats rs;
    rival_stats(id, &rs);
    c->state = CS_RACING;
    /* Rivals level up every race, like you do. Zero's own crew, in the two
       races without Sable, is a step ahead. */
    c->top = c->base_top = rs.speed + run.race * AI_SPEED_STEP + run.plus * AI_PLUS_SPEED +
        (CREW_RACE(run.race) ? AI_CREW_SPEED : 0);
    c->accel = CAR_ACCELERATION;
    c->turn = 6;
    c->armor_max = c->armor = rs.armor + run.race * AI_ARMOR_STEP + run.plus * 4;
    c->weapon[FRONT] = rs.front;
    c->weapon[REAR] = rs.rear;
    c->ammo_max = 8;
    c->ammo[0] = c->ammo[1] = 6;
    c->boost_max = 64;
    c->boost = 32;
    c->aggr = run.race + rs.aggr + run.plus * 6;
    c->ram = rs.ram;
    c->pal = i;
    gfx_load_body(i, bodies[id]);
    gfx_car_palette(i, id == RIVAL_SABLE ? 1 : id + 2);
    place_car(i, i);
}

/* He drives on one gun, a siren and a clock. No EMP, no U-turns. */
static void setup_enforcer(void) {
    Car *c = &cars[ENF];
    memset(c, 0, sizeof(Car));
    c->state = CS_RACING;
    c->top = c->base_top = cars[PLAYER].base_top;
    c->accel = 5;
    c->turn = 6;
    c->armor_max = c->armor = AI_ENFORCER_ARMOR + run.race;
    c->weapon[FRONT] = W_BLASTER;
    c->weapon[REAR] = W_BLASTER;
    c->ammo_max = 99;
    c->ammo[FRONT] = 99;
    c->boost_max = 64;
    c->aggr = 90;
    c->ram = 1;
    c->pal = SPAL_ENFORCER;
    race_heat = AI_HEAT_LIMIT;
    enf_time = AI_ENFORCER_STEPS;
}

void car_respawn(uint8_t i) BANKED {
    Car *c = &cars[i];
    uint8_t last = c->next_wp ? c->next_wp - 1 : wp_count - 1;
    c->x = wp_x[last] << 4;
    c->y = wp_y[last] << 4;
    c->ang = angle_to(wp_x[c->next_wp] - wp_x[last], wp_y[c->next_wp] - wp_y[last]);
    c->speed = 0;
    c->vx = c->vy = 0;
    c->px = wp_x[last];
    c->py = wp_y[last];
    c->spin = c->emp = c->boost_t = c->drift = 0;
    c->surf = SURF_ROAD;
    c->input = c->prev_input = 0;
    if (i == PLAYER) {
        slide_window = slide_chain = 0;
        wrong_ticks = 0;
        pulse = 30;
        look_x = look_y = 0;
        msg_timer = 0;
    }
    c->armor = c->armor_max;
    c->invuln = 45;
    c->stuck = 0;
    if (c->state != CS_FINISHED) c->state = CS_RACING;
}

static int16_t iabs(int16_t v) { return v < 0 ? -v : v; }

static uint16_t wp_dist(uint8_t i) {
    Car *c = &cars[i];
    return iabs((int16_t)c->px - wp_x[c->next_wp]) + iabs((int16_t)c->py - wp_y[c->next_wp]);
}

/* You start the last lap. If you are in the top two and the other one is right
   there on the screen, you both surge and it is between you. The race never stops. */
static void find_duel(void) {
    uint8_t i, foe = 0, ahead = 0;
    char m[21] = "DUEL VS ";
    for (i = 1; i < 4; i++)
        if (cars[i].passed > cars[PLAYER].passed) { foe = i; ahead++; }
    if (ahead > 1) return;
    if (!ahead)                 /* you lead: the best of the rest */
        for (i = 1; i < 4; i++)
            if (!foe || cars[i].place < cars[foe].place) foe = i;
    if (cars[foe].state != CS_RACING || (uint16_t)(cars[foe].px - cars[PLAYER].px + DUEL_CLOSE) >= 2 * DUEL_CLOSE ||
        (uint16_t)(cars[foe].py - cars[PLAYER].py + DUEL_CLOSE) >= 2 * DUEL_CLOSE) return;
    race_duel = foe;
    cars[PLAYER].top += DUEL_SPEED;
    cars[PLAYER].base_top += DUEL_SPEED;
    cars[foe].base_top += DUEL_SPEED;
    cars[PLAYER].boost_t = cars[foe].boost_t = DUEL_SURGE;
    rival_name(race_rival[foe - 1], m + 8);
    i = strlen(m);
    m[i] = '!';
    m[i + 1] = 0;
    hud_say(m, PAL_PIT);
    msg_timer = 60;
    sfx(SFX_GO);
}

static void lap_done(void) {
    Car *p = &cars[PLAYER];
    uint16_t t = race_frames - lap_start;
    uint8_t lap = p->passed / wp_count + 1, i;
    /* Anyone who crossed this line first has already passed one gate more. */
    for (i = 1; i < 4; i++)
        if (cars[i].passed > p->passed) race_trailed = 1;
    if (!race_best_lap || t < race_best_lap) race_best_lap = t;
    lap_start = race_frames;
    if (PMOD(MOD_AUTOREPAIR)) {
        p->armor += MODS_LAP_REPAIR;
        if (p->armor > p->armor_max) p->armor = p->armor_max;
    }
    p->ghost_used = 0;
    if (lap < track_laps) {
        char m[6] = "LAP 0";
        m[4] = '0' + lap;
        hud_message(m);
        sfx(SFX_LAP);
    }
    else if (lap == track_laps) { hud_message("FINAL LAP!"); sfx(SFX_LAP); find_duel(); }
}

/* The road can be wider than the gap between successive waypoint
   boxes. Consume the nearest in sequence, then stop. Gate the actual
   finish on its forward plane, not on entering a box before the line. */
static void check_progress(uint8_t i) {
    Car *c = &cars[i];
    uint8_t n = c->next_wp, skip;
    int16_t dx, dy;
    if (c->state != CS_RACING && c->state != CS_FINISHED) return;
    for (skip = 0; skip <= 2; skip++) {
        dx = (int16_t)c->px - wp_x[n];
        if (iabs(dx) <= WP_RADIUS) {
            dy = (int16_t)c->py - wp_y[n];
            if (iabs(dy) <= WP_RADIUS && (n ||
                dx * sin32[track_angle >> 3] >= dy * sin32[(track_angle >> 3) + 8])) break;
        }
        /* Stagger fallback probes; at full boost a car travels <32px in four steps. */
        if (!skip && ((frame_count + i) & 3)) return;
        if (++n == wp_count) n = 0;
    }
    if (skip > 2) return;
    /* Walk skipped gates too: wrap, lap bonuses and the final crossing
       must happen exactly once even if gate zero itself was missed. */
    do {
        if (!c->next_wp && i == PLAYER && c->state == CS_RACING) {
            if (!c->passed) lap_start = race_frames;
            else lap_done();
        }
        if (++c->next_wp == wp_count) c->next_wp = 0;
        if (c->state == CS_RACING && i != ENF && ++c->passed >= laps_needed) {
            c->state = CS_FINISHED;
            c->finish = ++finish_count;
            return;
        }
    } while (skip--);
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

/* Bring a car onto your tail: the nearest gate behind you that is off
   screen, already at full speed. Used by the Enforcer and by rivals you
   have left behind, so a lead never turns into an empty road. */
static uint8_t drop_in(uint8_t i) {
    Car *c = &cars[i], *p = &cars[PLAYER];
    uint8_t n = p->next_wp, k, a;
    int16_t sx, sy;
    if (i != ENF && car_on_screen(i)) return 0;
    for (k = 1; k < 5; k++) {
        if (p->passed < k) return 0;
        if (i != ENF && c->passed >= p->passed - k + 1) return 0;
        n = n ? n - 1 : wp_count - 1;
        sx = (int16_t)wp_x[n] - (int16_t)cam_x;
        sy = (int16_t)wp_y[n] - (int16_t)cam_y;
        if (sx > -16 && sx < 176 && sy > -16 && sy < 144) continue;
        c->next_wp = n + 1 < wp_count ? n + 1 : 0;
        if (i != ENF) c->passed = p->passed - k + 1;
        car_respawn(i);
        c->invuln = 0;
        c->speed = c->top;
        a = c->ang >> 3;
        c->vx = (sin32[a] * c->speed) >> 8;
        c->vy = -((sin32[a + 8] * c->speed) >> 8);
        return 1;
    }
    return 0;
}

/* Runs every eighth step. A fight needs two: after about two seconds with
   nobody on the screen, the closest rival behind you makes a move. */
static void keep_pressure(void) {
    Car *p = &cars[PLAYER];
    uint8_t i, best = NO_CAR;
    int16_t gap, least = 127;
    char m[21];
    if (p->state != CS_RACING || cars[ENF].state == CS_RACING) { lonely = 0; return; }
    for (i = 1; i < 4; i++) {
        if (cars[i].state != CS_RACING) continue;
        if (car_on_screen(i)) { lonely = 0; return; }
        gap = (int16_t)p->passed - cars[i].passed;
        if (gap >= 0 && gap < least) { least = gap; best = i; }
    }
    if (lonely < AI_LONELY_CHECKS) { lonely++; return; }
    if (best == NO_CAR || msg_timer) return;
    /* Too close to be moved up: a burst of turbo closes the last stretch. */
    if (!drop_in(best)) { cars[best].boost_t = 30; return; }
    lonely = 0;
    rival_name(race_rival[best - 1], m);
    i = strlen(m);
    str_copy(m + i, " ON YOUR TAIL!");
    hud_message(m);
    sfx(SFX_BEEP);
}

/* Counting dares are won on the spot; the others hold until the flag. You
   have to finish the race to win one of those. */
uint8_t dare_status(uint8_t over) BANKED {
    uint8_t won = 0;
    if (race_retired) return DARE_LOST;
    switch (run.bet) {
    case DARE_WRECKS: won = race_kills >= DARE_WRECK_GOAL; break;
    case DARE_LUCKY: won = race_lucky >= DARE_LUCKY_GOAL; break;
    case DARE_SLIDES: won = race_slides >= DARE_SLIDE_GOAL; break;
    case DARE_LEAD:
        if (race_trailed) return DARE_LOST;
        won = over && race_place == 1;
        break;
    case DARE_SAFE:
        if (race_wrecked) return DARE_LOST;
        won = over && cars[PLAYER].finish;
        break;
    default:
        if (run.bet == DARE_NO_GUN ? race_fired : race_turbo) return DARE_LOST;
        won = over && race_place == 1;
    }
    return won ? DARE_WON : over ? DARE_LOST : DARE_OPEN;
}

/* The Enforcer arrives behind you, warns with his siren, fires one burst,
   then breathes. Outlast the clock or wreck him. */
static void run_enforcer(void) {
    Car *c = &cars[ENF], *p = &cars[PLAYER];
    uint8_t phase = frame_count & 127;
    int16_t d, dx, dy;
    /* A wrecked Enforcer finishes burning first. One already on your tail
       stays where he is and starts his clock again. */
    if (heat_call && !msg_timer && p->state == CS_RACING && c->state != CS_WRECKED) {
        uint8_t chasing = c->state == CS_RACING;
        if (chasing) enf_time = AI_ENFORCER_STEPS;
        else setup_enforcer();
        if (chasing || drop_in(ENF)) {
            hud_message(heat_call == HEAT_BOSS ? "ZERO DOWN! ENFORCER!" : "3 WRECKS! ENFORCER!");
            heat_call = 0;
            sfx(SFX_SIREN);
        } else c->state = CS_OFF;
    }
    if (c->state != CS_RACING) { siren = 0; return; }
    d = (int16_t)p->next_wp - c->next_wp;
    if (d < 0) d += wp_count;
    enf_ahead = d ? d > (wp_count >> 1) : wp_dist(ENF) < wp_dist(PLAYER);
    dx = iabs((int16_t)c->px - (int16_t)p->px);
    dy = iabs((int16_t)c->py - (int16_t)p->py);
    c->top = enf_ahead ? c->base_top - (c->base_top >> 2) :
             dx + dy > 110 ? c->base_top + 28 : c->base_top;
    if (enf_time) {
        enf_time--;
        siren = phase >= 8 && phase < 76 && !enf_ahead;
        if (phase == 8 && siren && car_on_screen(ENF)) sfx(SFX_SIREN);
    } else {
        siren = 0;
        c->top = c->base_top >> 1;
        if (!car_on_screen(ENF)) {
            c->state = CS_OFF;
            race_heat = 0;
            hud_message("ENFORCER LOST YOU!");
            sfx(SFX_LAP);
        }
    }
}

static uint8_t solid_car(uint8_t i) {
    return cars[i].state == CS_RACING || cars[i].state == CS_FINISHED;
}

static void bump(Car *a, Car *b, uint8_t ia, uint8_t ib) {
    if (a->ram && !a->ram_cd && b->state == CS_RACING) {
        damage_car(ib, a->ram, ia);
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
            if (i != PLAYER || run.ride != RIDE_BRUTE) a->speed -= a->speed >> 3;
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
    if (c->cooldown[FRONT]) c->cooldown[FRONT]--;
    if (c->cooldown[REAR]) c->cooldown[REAR]--;
    if (i != PLAYER && c->state == CS_RACING && ++c->reload >= AI_RELOAD_TICKS) {
        c->reload = 0;
        if (c->ammo[FRONT] < c->ammo_max) c->ammo[FRONT]++;
        if (c->ammo[REAR] < c->ammo_max) c->ammo[REAR]++;
    }
    if (c->ram_cd) c->ram_cd--;
    if (c->bump_cd) c->bump_cd--;
    if (c->state == CS_WRECKED && !--c->timer) {
        if (i == ENF) c->state = CS_OFF;
        else car_respawn(i);
    }
}

static uint8_t blocked(uint16_t x, uint16_t y) {
    uint16_t px = x >> 4, py = y >> 4;
    return surf_at(px - 5, py - 5) == SURF_SOLID || surf_at(px + 5, py - 5) == SURF_SOLID ||
           surf_at(px - 5, py + 5) == SURF_SOLID || surf_at(px + 5, py + 5) == SURF_SOLID;
}

/* ---------------------------------------------------------------- camera + drawing */
static int8_t look(int8_t current, int16_t velocity) {
    int16_t target = velocity >> 1;
    if (target > 22) target = 22;
    if (target < -22) target = -22;
    if (current < target) return current + 1;
    if (current > target) return current - 1;
    return current;
}

static void update_camera(void) {
    int16_t cx = (int16_t)cars[PLAYER].px - 80;
    int16_t cy = (int16_t)cars[PLAYER].py - 64;
    int16_t maxx = (int16_t)track_w * 16 - 160;
    int16_t maxy = (int16_t)track_h * 16 - 128;
    /* Pan back during the penalty instead of rebuilding the entire
       tile map with the LCD on when the car reappears. */
    if (cars[PLAYER].state == CS_WRECKED && cars[PLAYER].timer <= 32) {
        uint8_t last = cars[PLAYER].next_wp ? cars[PLAYER].next_wp - 1 : wp_count - 1;
        cx = (int16_t)wp_x[last] - 80;
        cy = (int16_t)wp_y[last] - 64;
    }
    look_x = look(look_x, cars[PLAYER].vx);
    look_y = look(look_y, cars[PLAYER].vy);
    cx += look_x;
    cy += look_y;
    if (shake) {
        cx += shake & 1 ? 2 : -2;
        cy += shake & 2 ? 1 : -1;
        shake--;
    }
    /* Keep ordinary scrolling within one streamed row/column per step. */
    if (!snap_camera) {
        if (cx > (int16_t)cam_x + 8) cx = cam_x + 8;
        if (cx < (int16_t)cam_x - 8) cx = cam_x - 8;
        if (cy > (int16_t)cam_y + 8) cy = cam_y + 8;
        if (cy < (int16_t)cam_y - 8) cy = cam_y - 8;
    }
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    if (cx > maxx) cx = maxx;
    if (cy > maxy) cy = maxy;
    cam_x = cx;
    cam_y = cy;
    if (snap_camera) {
        track_draw_all(cam_x, cam_y);
        snap_camera = 0;
    } else track_scroll(cam_x, cam_y);
    scx_shadow = (uint8_t)cam_x;
    scy_shadow = (uint8_t)cam_y;
}

static void draw_car(uint8_t i) {
    Car *c = &cars[i];
    uint8_t s = 1 + i * 2, d, f, prop, base, t1, t2;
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
        base = CAR_TILE(i) + (f << 2);
        prop |= S_BANK;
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
/* First OAM entry so the guide survives even a five-car pileup.
   Only the upper 8x8 of the 8x16 object is opaque. */
static void draw_guide(void) {
    Car *p = &cars[PLAYER];
    uint8_t target = angle_to(wp_x[p->next_wp] - p->px, wp_y[p->next_wp] - p->py);
    uint8_t diff = target - p->ang;
    uint8_t a = p->ang >> 3;
    if (p->state == CS_RACING && !p->spin && diff >= 79 && diff <= 177) {
        if (wrong_ticks < 15) wrong_ticks++;
        if (wrong_ticks == 15) msg_timer = 0;
    } else wrong_ticks = 0;
    set_sprite_tile(0, PORTRAIT_BASE + (((target + 16) >> 5) & 7) * 2);
    set_sprite_prop(0, (pulse & 4) ? SPAL_FX : SPAL_PICKUP);
    move_sprite(0, 84, (pulse & 4) ? 22 : 19);
    if (pulse) pulse--;
    if (p->state == CS_RACING && (p->boost_t || p->drift >= 3) && (frame_count & 1)) {
        set_sprite_tile(35, (uint8_t)(CELL_TILE(CELL_RAIL_SPARK) + 2));
        set_sprite_prop(35, p->boost_t || p->drift == drift_need ? SPAL_FX : SPAL_PICKUP);
        move_sprite(35, p->px - cam_x + 4 - (sin32[a] >> 3),
                    p->py - cam_y + 8 + (sin32[a + 8] >> 3));
    } else move_sprite(35, 0, 0);
}

/* Four streaks are enough to read as rain. They use the last sprites, so
   limit_sprites() drops them first on a busy line. */
static uint8_t rain_x[4], rain_y[4];
static void draw_rain(void) {
    uint8_t i;
    if (run.twist[run.race] != TW_RAIN) return;
    for (i = 0; i < 4; i++) {
        rain_x[i] -= 5;
        rain_y[i] += 11;
        if (rain_y[i] > 126) { rain_y[i] = 8; rain_x[i] = rng(); }
        if (rain_x[i] > 168) rain_x[i] -= 88;
        set_sprite_tile(36 + i, CELL_TILE(CELL_RAIN_STAR));
        set_sprite_prop(36 + i, SPAL_PICKUP);
        move_sprite(36 + i, rain_x[i], rain_y[i] + 16);
    }
}

static void draw_all(void) {
    uint8_t i;
    draw_guide();
    for (i = 0; i < MAX_CARS; i++) draw_car(i);
}

/* Cars and guide take priority. Count 8-line bands conservatively:
   an unaligned 8x16 object can touch three bands. If a band fills,
   hide lower-priority effects as whole objects, not torn scanlines. */
static void limit_sprites(void) {
    static uint8_t bands[22];
    volatile OAM_item_t *obj = shadow_OAM;
    uint8_t i, y, b;
    memset(bands, 0, sizeof(bands));
    for (i = 0; i < 40; i++, obj++) {
        y = obj->y;
        if (!y) continue;
        b = y >> 3;
        if (y >= 152 || bands[b] >= 10 || bands[b + 1] >= 10 ||
            ((y & 7) && bands[b + 2] >= 10)) {
            obj->y = 0;
            continue;
        }
        bands[b]++;
        bands[b + 1]++;
        if (y & 7) bands[b + 2]++;
    }
}

static void countdown(void) {
    /* Say how to pause while there is time to read it. */
    static const char * const steps[4] = {"3  START: PAUSE", "2  START: PAUSE", "1  START: PAUSE", "GO!"};
    uint8_t s, f;
    for (s = 0; s < 4; s++) {
        hud_message(steps[s]);
        sfx(s < 3 ? SFX_BEEP : SFX_GO);
        if (s == 3) break;
        for (f = 0; f < 40; f++) frame();
    }
}

/* Returns 1 if the player chose to retire. */
static uint8_t pause_menu(uint8_t district) {
    music_pause();
    screen_off();
    cls();
    gfx_menu_palettes();
    print(0, 0, "PAUSED");
    print(10, 0, "ARMOR");
    print_num(16, 0, cars[PLAYER].armor, 2);
    attr_rect(0, 0, 20, 1, 2);
    car_sheet(1);
    if (run.bet) {
        if (IS_DARE(run.bet)) {
            print(0, 14, "DARE:");
            attr_rect(0, 14, 5, 1, 6);
        }
        bet_text(strbuf);
        print(0, 15, strbuf);
        attr_rect(0, 15, 20, 1, 5);
    }
    print(0, 17, "START:GO SELECT:QUIT");
    attr_rect(0, 17, 20, 1, 3);
    screen_on();
    for (;;) {
        frame();
        if (joy_pressed & J_START) break;
        if (joy_pressed & J_SELECT) {
            if (quit_screen(1)) return 1;
            break;
        }
    }
    screen_off();
    gfx_load_race(district);
    track_draw_all(cam_x, cam_y);
    SCX_REG = scx_shadow = (uint8_t)cam_x;
    SCY_REG = scy_shadow = (uint8_t)cam_y;
    msg_timer = 0;
    hud_init();
    hud_split = 1;
    hud_draw(0);
    hud_draw(1);
    draw_all();
    screen_on();
    music_resume();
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
    uint8_t i, rivals_done, tick, step, pressed, late = 0;
    uint8_t district = TRACK_ID(track) >> 1;
    Car *p = &cars[PLAYER];
    Car *c;
    int16_t pace, delta;
    if (district > 4) district = 4;

    screen_off();
    cls();
    gfx_load_race(district);
    track_load(track, run.twist[run.race] == TW_TRAPS);
    memset(cars, 0, sizeof(cars));
    setup_player();
    gfx_load_body(ENF, BODY_POLICE);     /* loaded now, so a siren never stalls the race */
    for (i = 0; i < 3; i++) setup_rival(i + 1, race_rival[i]);
    race_heat = heat_call = siren = enf_ahead = fair_cd = lonely = 0;
    slide_chain = slide_window = slide_event = lucky_event = race_lucky = 0;
    sable_ally = run.hearts >= HEARTS_ALLY;
    if (race_enforcer) { setup_enforcer(); place_car(ENF, 4); }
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
    race_bounty = race_damage = 0;
    race_slides = race_fired = race_turbo = race_trailed = 0;
    race_duel = turbo_ask = 0;
    dare_told = !IS_DARE(run.bet);
    race_best_lap = 0;
    update_places();
    shake = hitstop = pulse = wrong_ticks = look_x = look_y = 0;
    kill_victim = NO_CAR;
    snap_camera = 1;
    update_camera();
    SCX_REG = scx_shadow;
    SCY_REG = scy_shadow;
    hud_init();
    hud_split = 1;
    draw_all();
    hud_draw(0);
    hud_draw(1);
    screen_on();
    race_song = TRACK_ID(track) == ZERO_POINT ? SONG_ZERO : SONG_RACE;
    music_play(race_song);
    countdown();
    /* On the grid from the start: say why he is here. */
    if (race_enforcer) hud_message(run.bet == BET_VOLT ? "HE WANTS HEX'S CAR!" : "ENFORCER ON PATROL!");

    tick = (uint8_t)sys_time;
    step = 0;
    for (;;) {
        PM(7);
        /* fixed 30 steps per second; game logic counts steps in frame_count */
        pressed = late;
        late = 0;
        while ((uint8_t)((uint8_t)sys_time - tick) < 2) {
            frame();
            pressed |= joy_pressed;
        }
        /* A busy step may have already crossed the second VBlank. */
        input_update();
        pressed |= joy_pressed;
        joy_pressed = pressed;
        race_frames += (uint8_t)((uint8_t)sys_time - tick);
        tick = (uint8_t)sys_time;
        frame_count = ++step;
        PM(0);
        if (!(frame_count & 7)) gfx_race_anim(frame_count >> 3, siren);
        if (hitstop) { hitstop--; late = pressed; continue; }  /* a tap in a freeze still counts */

        /* input */
        if (p->state == CS_FINISHED) {
            ai_update(PLAYER);
#ifdef AUTOPILOT
        } else if (!(joy & J_SELECT)) {
            ai_update(PLAYER);
            if (run.bet == DARE_NO_GUN) p->input &= ~J_B;
            if (run.bet == DARE_NO_TURBO) p->input &= ~J_UP;
#endif
        } else {
            if ((joy_pressed & J_START) && !end_timer) {
                if (pause_menu(district)) { race_retired = 1; break; }
                tick = (uint8_t)sys_time;
                continue;
            }
            p->input = joy | (joy_pressed & (J_B | J_DOWN | J_UP));
        }
        if (p->state == CS_RACING) {
            if (p->input & J_B) fire_weapon(PLAYER, FRONT);
            if ((p->input & J_DOWN) && !(p->prev_input & J_DOWN)) fire_weapon(PLAYER, REAR);
        }
        for (i = 1; i < MAX_CARS; i++) {
            c = &cars[i];
            if (c->state != CS_RACING && c->state != CS_FINISHED) continue;
            /* Plan on alternating steps, but integrate steering and gas
               every step. Do not repeat a one-shot decision. */
            if ((frame_count + i) & 1) {
                c->input &= J_A | J_LEFT | J_RIGHT;
                continue;
            }
            ai_update(i);
            if (c->state != CS_RACING) continue;
            if (c->input & J_B) fire_weapon(i, FRONT);
            if (c->input & J_DOWN) fire_weapon(i, REAR);
            /* Rubber band: rivals far ahead ease off, less so late in the
               season, and rivals far behind push harder. A fast car keeps
               most of what you paid for: the field only follows to `slack`. */
            if (i != ENF) {
                pace = p->base_top - AI_SLACK;
                if (pace < c->base_top) pace = c->base_top;
                delta = (int16_t)p->passed - c->passed;
                if (delta > 0) {
                    c->top = c->base_top + (delta > 1 ? AI_CATCH_UP : AI_CATCH_UP / 2);
                    if (c->top < p->base_top + 24) c->top = p->base_top + 24;
                } else if (delta < 0 && i != race_duel) {    /* no mercy in a duel */
                    c->top = pace - (delta < -1 ? AI_EASE_OFF - run.race * AI_EASE_STEP : AI_EASE_OFF / 4);
                    if (!car_on_screen(i)) c->top -= AI_SLACK;      /* wait for the fight */
                    c->input &= ~J_UP;
                } else c->top = pace;
            }
        }
        if (fair_cd) fair_cd--;
        if (slide_window) slide_window--;
        run_enforcer();

        PM(1);
        /* simulate */
        for (i = 0; i < MAX_CARS; i++) {
            tick_timers(i);
            if (cars[i].state == CS_RACING || cars[i].state == CS_FINISHED) car_physics(i);
        }
        PM(2);
        collide_cars();
        sync_pixels();
        for (i = 0; i < MAX_CARS; i++) check_progress(i);
        PM(3);
        update_camera();
        PM(6);
        DISABLE_OAM_DMA;
        weapons_update();
        PM(4);
        if ((frame_count & 7) == 0) { update_places(); keep_pressure(); }
        PM(5);

        /* draw */
        if (kill_victim != NO_CAR && !end_timer) {
            char m[21] = "WRECKED ";
            if (kill_victim == ENF) str_copy(m + 8, "ENFORCER!");
            else {
                uint8_t id = race_rival[kill_victim - 1];
                if (id == RIVAL_SABLE || id == RIVAL_ZERO) wreck_banter(id, m);
                else rival_name(id, m + 8);
            }
            hud_message(m);
            msg_timer = 36;
            kill_victim = NO_CAR;
            lucky_event = slide_event = 0;
        } else if (lucky_event && !end_timer) {
            hud_message("LUCKY STRIKE!");
            msg_timer = 24;
            lucky_event = 0;
        } else if (slide_event && !end_timer) {
            if (slide_chain > 1 && !msg_timer) {
                char m[12] = "SLIDE X2!";
                m[7] = '0' + slide_chain;
                hud_message(m);
                msg_timer = 24;
            }
            if (PMOD(MOD_SHOCK)) { emp_blast(PLAYER); sfx(SFX_EMP); }
            slide_event = 0;
        }
        if (!dare_told && !msg_timer && !end_timer && !(frame_count & 7)) {
            i = dare_status(0);
            if (i != DARE_OPEN) {
                hud_message(i == DARE_WON ? "DARE WON!" : run.bet == DARE_NO_GUN ? "SHOT! DARE LOST!" :
                            run.bet == DARE_NO_TURBO ? "TURBO! DARE LOST!" : "DARE LOST!");
                sfx(i == DARE_WON ? SFX_HEART : SFX_DENY);
                dare_told = 1;
            }
        }
        draw_rain();
        draw_all();
        limit_sprites();
        ENABLE_OAM_DMA;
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
