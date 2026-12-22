/* Item names, your car's sheet, and the garage: one screen, one choice. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "shop.h"
#include "screens.h"

static const char * const weapon_names[NUM_WEAPONS] = {
    "BLASTER", "MISSILE", "MINES", "EMP PULSE", "OIL SLICK", "RAIL GUN"
};
static const char * const weapon_desc[NUM_WEAPONS] = {
    "FAST SHOTS. " STR(BLASTER_DAMAGE) " DAMAGE EACH.",
    "FOLLOWS CARS AHEAD. " STR(MISSILE_DAMAGE) " DAMAGE.",
    "BLOWS UP WHOEVER IS BEHIND YOU. " STR(MINES_DAMAGE) " DAMAGE.",
    "ZAPS EVERY CAR NEAR YOU. THEY SLOW DOWN.",
    "CARS BEHIND YOU SPIN OUT.",
    "HITS EVERY CAR IN LINE. " STR(RAIL_DAMAGE) " DAMAGE.",
};
static const char * const mod_names[NUM_MODS] = {
    "RICOCHET", "LUCKY DICE", "OVERCLOCK", "NITRO TANK", "SLIPSTREAM", "LONG BURN",
    "SPIKE RAM", "SCRAP MAGNET", "GHOST PLATE",
    "TWIN SHOT", "LEECH ROUNDS", "SHOCK DRIFT", "AUTO-REPAIR",
    "GLASS CANNON", "OVERDRIVE", "PHANTOM"
};
static const char * const mod_desc[NUM_MODS] = {
    "YOUR SHOTS BOUNCE OFF WALLS.",
    "LUCKY STRIKES HAPPEN TWICE AS OFTEN.",
    "EVERY HIT YOU LAND FILLS YOUR TURBO.",
    "HOLD 3 TURBOS INSTEAD OF 2.",
    "DRIVE CLOSE BEHIND A CAR TO FILL TURBO.",
    "SLIDE BOOSTS LAST TWICE AS LONG.",
    "RAM CARS FOR +" STR(MODS_SPIKE_DAMAGE) " DAMAGE.",
    "EACH CAR YOU WRECK REPAIRS " STR(MODS_SCRAP_REPAIR) " ARMOR.",
    "BLOCKS THE FIRST HIT OF EVERY LAP.",
    "YOUR GUN FIRES TWO SHOTS SIDE BY SIDE.",
    "EVERY HIT YOU LAND REPAIRS " STR(MODS_LEECH_REPAIR) " ARMOR.",
    "SLIDE BOOSTS ZAP CARS NEAR YOU.",
    "REPAIRS " STR(MODS_LAP_REPAIR) " ARMOR EVERY LAP.",
    "DOUBLE DAMAGE. YOU TAKE DOUBLE TOO.",
    "MUCH FASTER, BUT YOU SLIDE WIDE.",
    "DRIVE THROUGH CARS. " STR(MODS_PHANTOM_PENALTY) " LESS ARMOR.",
};
static const char * const class_names[NUM_CLASSES] = { "ATTACK", "SPEED", "ARMOR" };
static const char * const set_desc[NUM_CLASSES] = {
    "SET: FASTER RELOAD", "SET: +TOP SPEED", "SET: +" STR(MODS_SET_ARMOR) " ARMOR"
};
static const uint8_t class_pal[NUM_CLASSES] = { 5, 3, 4 };
static const char * const tune_names[NUM_TUNES] = { "ENGINE", "ARMOR", "TIRES", "AMMO" };
static const char * const tune_desc[NUM_TUNES] = {
    "HIGHER TOP SPEED.", "+" STR(CAR_PLATING_STEP) " ARMOR.", "TURNS SHARPER.",
    "CARRY +" STR(CAR_RACK_STEP) " AMMO."
};

enum { K_TUNE, K_MOD, K_WEAPON };

typedef struct {
    uint8_t kind, id;
} Offer;

static Offer offers[3];
static uint8_t num_offers;

void weapon_name(uint8_t id, char *out) BANKED {
    str_copy(out, weapon_names[id]);
}

static void mod_row(uint8_t y, uint8_t slot) {
    uint8_t id = run.mods[slot];
    fill_area(1, y, 19, 1, 0);
    put_tile(2, y, '1' - 32 + slot);
    print(4, y, id == NO_ITEM ? "EMPTY SLOT" : mod_names[id]);
    attr_rect(1, y, 19, 1, id == NO_ITEM ? 6 : class_pal[mod_class(id)]);
}

/* Fifteen rows: everything bolted to the car, in plain words. */
void car_sheet(uint8_t y) BANKED {
    uint8_t i, id;
    print(0, y, "B: GUN");
    print(8, y, weapon_names[run.weapon[FRONT]]);
    print(0, y + 1, "DN:DROP");
    print(8, y + 1, weapon_names[run.weapon[REAR]]);
    attr_rect(8, y, 12, 2, 2);
    for (i = 0; i < NUM_TUNES; i++) {
        id = (i & 1) * 10;
        print(id, y + 2 + (i >> 1), tune_names[i]);
        print(id + 7, y + 2 + (i >> 1), "+");
        print_num(id + 8, y + 2 + (i >> 1), run.tune[i], 1);
        if (!run.tune[i]) attr_rect(id, y + 2 + (i >> 1), 9, 1, 6);
    }
    y += 4;
    for (i = 0; i < MAX_MODS; i++, y += 3) {
        id = run.mods[i];
        mod_row(y, i);
        if (id != NO_ITEM) print_wrap(0, y + 1, 20, 2, mod_desc[id]);
    }
    for (i = 0; i < NUM_CLASSES; i++)
        if (class_count(i) >= 2) {
            print(0, y, set_desc[i]);
            attr_rect(0, y, 20, 1, class_pal[i]);
        }
}

/* ---------------------------------------------------------------- the garage */
static uint8_t free_slot(void) {
    uint8_t i;
    for (i = 0; i < MAX_MODS; i++)
        if (run.mods[i] == NO_ITEM) return i;
    return NO_ITEM;
}

static uint8_t available(uint8_t kind, uint8_t id) {
    uint8_t i;
    for (i = 0; i < num_offers; i++)
        if (offers[i].kind == kind && offers[i].id == id) return 0;
    if (kind == K_TUNE) return run.tune[id] < MAX_TUNE_LEVEL;
    if (kind == K_WEAPON) return run.weapon[WEAPON_SLOT(id)] != id;
    return !has_mod(id);
}

/* Half of the mod rolls look for a class you already own, so a build can
   come together inside one season. */
static uint8_t roll(uint8_t kind, uint8_t start, uint8_t end) {
    uint8_t id, slot, count = 0, want = NO_ITEM, pool[NUM_MODS];
    if (kind == K_MOD && (rng() & 1)) {
        slot = rng_range(MAX_MODS);
        if (run.mods[slot] != NO_ITEM) want = mod_class(run.mods[slot]);
    }
    for (;;) {
        for (id = start; id < end; id++)
            if (available(kind, id) && (want == NO_ITEM || mod_class(id) == want)) pool[count++] = id;
        if (count || want == NO_ITEM) break;
        want = NO_ITEM;
    }
    if (!count) return 0;
    offers[num_offers].kind = kind;
    offers[num_offers++].id = pool[rng_range(count)];
    return 1;
}

/* Winning puts a rare or risky mod on the shelf. */
static void roll_offers(void) {
    num_offers = 0;
    if (run.place != 1 || !roll(K_MOD, MOD_FIRST_RARE, NUM_MODS)) roll(K_MOD, 0, MOD_FIRST_RARE);
    if (rng() & 1) roll(K_WEAPON, 0, NUM_WEAPONS);
    else roll(K_MOD, 0, MOD_FIRST_RARE);
    roll(K_TUNE, 0, NUM_TUNES);
    while (num_offers < 3 && roll(K_MOD, 0, NUM_MODS));
}

static const char *offer_name(const Offer *o) {
    return o->kind == K_TUNE ? tune_names[o->id] :
           o->kind == K_WEAPON ? weapon_names[o->id] : mod_names[o->id];
}

static uint8_t offer_pal(const Offer *o) {
    return o->kind == K_MOD ? class_pal[mod_class(o->id)] : o->kind == K_WEAPON ? 2 : PAL_UI;
}

static void draw_cred(void) {
    put_tile(14, 0, UI_CRED);
    print_num(15, 0, run.cred, 4);
    attr_rect(14, 0, 6, 1, 4);
}

static void draw_offers(uint8_t sel) {
    static const char * const tags[] = { "TUNE", " MOD", " GUN", "DROP" };
    uint8_t i, y;
    const Offer *o = offers;
    for (i = 0; i < num_offers; i++, o++) {
        y = 2 + i;
        fill_area(0, y, 20, 1, 0);
        if (i == sel) put_tile(0, y, UI_CURSOR);
        print(2, y, offer_name(o));
        print(16, y, tags[o->kind == K_WEAPON ? 2 + WEAPON_SLOT(o->id) : o->kind]);
        attr_rect(0, y, 20, 1, offer_pal(o));
    }
}

/* What it is, what it does, what it costs you, in that order. */
static void show_offer(const Offer *o) {
    uint8_t cls, slot;
    fill_area(0, 6, 20, 5, 0);
    attr_rect(0, 6, 20, 5, PAL_UI);
    if (o->kind == K_TUNE) {
        print(0, 6, "TUNE-UP");
        print_wrap(0, 7, 20, 2, tune_desc[o->id]);
        print(0, 9, "LEVEL   TO   OF " STR(MAX_TUNE_LEVEL));
        print_num(6, 9, run.tune[o->id], 1);
        print_num(11, 9, run.tune[o->id] + 1, 1);
        print(0, 10, "NEVER USES A SLOT");
    } else if (o->kind == K_WEAPON) {
        slot = WEAPON_SLOT(o->id);
        print(0, 6, slot == FRONT ? "GUN (B BUTTON)" : "DROP (DOWN)");
        print_wrap(0, 7, 20, 2, weapon_desc[o->id]);
        print(0, 10, "REPLACES");
        print(9, 10, weapon_names[run.weapon[slot]]);
    } else {
        cls = mod_class(o->id);
        print(0, 6, class_names[cls]);
        print(strlen(class_names[cls]) + 1, 6, o->id >= MOD_FIRST_RISKY ? "MOD - RISKY!" :
              o->id >= MOD_FIRST_RARE ? "MOD - RARE!" : "MOD");
        print_wrap(0, 7, 20, 2, mod_desc[o->id]);
        if (class_count(cls) == 1) {
            print(0, 9, set_desc[cls]);
            attr_rect(0, 9, 20, 1, 2);
        }
        slot = free_slot();
        if (slot == NO_ITEM) print(0, 10, "SLOTS FULL: SWAP ONE");
        else {
            print(0, 10, "USES SLOT   OF " STR(MAX_MODS));
            print_num(10, 10, slot + 1, 1);
        }
    }
    attr_rect(0, 6, 20, 1, offer_pal(o));
    attr_rect(0, 10, 20, 1, 3);
}

static void draw_car(void) {
    uint8_t i;
    print(0, 12, weapon_names[run.weapon[FRONT]]);
    print(9, 12, "+");
    print(11, 12, weapon_names[run.weapon[REAR]]);
    attr_rect(0, 12, 20, 1, 2);
    for (i = 0; i < MAX_MODS; i++) mod_row(13 + i, i);
}

static void draw_help(uint8_t price) {
    fill_area(0, 16, 20, 2, 0);
    attr_rect(0, 16, 20, 2, PAL_UI);
    print(0, 16, "SELECT:RESTOCK -");
    print_num(16, 16, price, 1);
    if (run.cred < price) attr_rect(0, 16, 20, 1, 6);
    print(0, 17, "A:TAKE   B:SKIP +" STR(PAY_SKIP));
}

/* Choose which mod comes off, on the same screen. B always goes back. */
static uint8_t swap_slot(uint8_t incoming) {
    uint8_t slot = 0;
    fill_area(0, 16, 20, 2, 0);
    print(0, 17, "A:SWAP   B:BACK");
    for (;;) {
        fill_area(0, 6, 20, 5, 0);
        attr_rect(0, 6, 20, 5, PAL_UI);
        print(0, 6, "TAKE OFF:");
        print_wrap(0, 7, 20, 2, mod_desc[run.mods[slot]]);
        print(0, 9, "PUT ON:");
        print(0, 10, mod_names[incoming]);
        attr_rect(0, 6, 20, 1, 5);
        attr_rect(0, 9, 20, 2, 4);
        put_tile(0, 13 + slot, UI_CURSOR);
        do { frame(); } while (!(joy_pressed & (J_UP | J_DOWN | J_A | J_B)));
        put_tile(0, 13 + slot, 0);
        if (joy_pressed & J_B) return NO_ITEM;
        if (joy_pressed & J_A) return slot;
        if (joy_pressed & J_UP) slot = slot ? slot - 1 : MAX_MODS - 1;
        else slot = slot + 1 < MAX_MODS ? slot + 1 : 0;
        sfx(SFX_MOVE);
    }
}

/* Returns 0 if the player backed out of a swap. */
static uint8_t take(const Offer *o) {
    uint8_t slot;
    if (o->kind == K_TUNE) run.tune[o->id]++;
    else if (o->kind == K_WEAPON) run.weapon[WEAPON_SLOT(o->id)] = o->id;
    else {
        slot = free_slot();
        if (slot == NO_ITEM) slot = swap_slot(o->id);
        if (slot == NO_ITEM) return 0;
        run.mods[slot] = o->id;
    }
    return 1;
}

void garage_screen(void) BANKED {
    uint8_t sel = 0, price = PAY_REROLL, redraw = 1;
    screen_off();
    cls();
    gfx_menu_palettes();
    print(0, 0, "PICK 1 PART");
    attr_rect(0, 0, 14, 1, 2);
    if (run.place == 1) print(0, 1, "YOU WON: RARE PART!");
    attr_rect(0, 1, 20, 1, 5);
    fill_area(0, 5, 20, 1, UI_NEON);
    attr_rect(0, 5, 20, 1, 6);
    fill_area(0, 11, 20, 1, UI_NEON);
    print(1, 11, "YOUR CAR");
    attr_rect(0, 11, 20, 1, 6);
    roll_offers();
    music_play(SONG_SHOP);
    screen_on();
    for (;;) {
        if (redraw) {
            draw_cred();
            draw_car();
            draw_help(price);
            draw_offers(sel);
            show_offer(&offers[sel]);
            redraw = 0;
        }
        frame();
        if (joy_pressed & (J_UP | J_DOWN)) {
            if (joy_pressed & J_UP) sel = sel ? sel - 1 : num_offers - 1;
            else sel = sel + 1 < num_offers ? sel + 1 : 0;
            sfx(SFX_MOVE);
            redraw = 1;
        } else if (joy_pressed & J_SELECT) {
            if (run.cred < price) { sfx(SFX_DENY); continue; }
            run.cred -= price;
            if (price < 200) price += PAY_REROLL;
            roll_offers();
            sel = 0;
            sfx(SFX_BUY);
            redraw = 1;
        } else if (joy_pressed & J_B) {
            change_cred(PAY_SKIP);
            sfx(SFX_PICKUP);
            return;
        } else if (joy_pressed & (J_A | J_START)) {
            if (take(&offers[sel])) {
                /* Show the part on the car before leaving. */
                sfx(SFX_BUY);
                draw_car();
                fill_area(0, 16, 20, 2, 0);
                print(6, 17, "BOLTED ON");
                attr_rect(0, 17, 20, 1, 4);
                wait_frames(35);
                return;
            }
            redraw = 1;
        }
    }
}
