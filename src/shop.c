/* Item names, your car's sheet, and the garage where Cred becomes speed. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "race.h"
#include "shop.h"
#include "story.h"
#include "save.h"
#include "screens.h"

static const char * const weapon_names[NUM_WEAPONS] = {
    "BLASTER", "MISSILE", "MINES", "EMP PULSE", "OIL SLICK", "RAIL GUN"
};
/* The first word, for places where two weapons share a line. */
static const char * const weapon_short[NUM_WEAPONS] = {
    "BLASTER", "MISSILE", "MINES", "EMP", "OIL", "RAIL"
};
/* One row each; the row below says what comes off. */
static const char * const weapon_desc[NUM_WEAPONS] = {
    "RAPID. " STR(BLASTER_DAMAGE) " DAMAGE.",
    "HOMES IN. " STR(MISSILE_DAMAGE) " DAMAGE.",
    "TRAP. " STR(MINES_DAMAGE) " DAMAGE.",
    "ZAPS CARS NEAR YOU.",
    "CARS BEHIND SPIN.",
    "PIERCES. " STR(RAIL_DAMAGE) " DAMAGE."
};
static const char * const mod_names[NUM_MODS] = {
    "RICOCHET", "LUCKY DICE", "OVERCLOCK", "NITRO TANK", "SLIPSTREAM", "LONG BURN",
    "SPIKE RAM", "SCRAP MAGNET", "GHOST PLATE",
    "TWIN SHOT", "LEECH ROUNDS", "SHOCK DRIFT", "AUTO-REPAIR",
    "GLASS CANNON", "OVERDRIVE", "PHANTOM"
};
/* At most two rows of 17. */
static const char * const mod_desc[NUM_MODS] = {
    "SHOTS BOUNCE OFF WALLS.",
    "TWICE THE LUCKY STRIKES.",
    "HITS FILL YOUR TURBO.",
    "HOLD 3 TURBOS, NOT 2.",
    "TAILGATE TO FILL TURBO.",
    "SLIDE BOOSTS LAST TWICE AS LONG.",
    "RAM CARS FOR " STR(MODS_SPIKE_DAMAGE) " DAMAGE.",
    "EACH WRECK FIXES " STR(MODS_SCRAP_REPAIR) " ARMOR.",
    "BLOCKS ONE HIT EVERY LAP.",
    "FIRE TWO SHOTS AT ONCE.",
    "EACH HIT FIXES " STR(MODS_LEECH_REPAIR) " ARMOR.",
    "SLIDE BOOSTS ZAP CARS NEAR YOU.",
    "FIXES " STR(MODS_LAP_REPAIR) " ARMOR EACH LAP.",
    "DEAL DOUBLE. TAKE DOUBLE.",
    "MORE TOP SPEED. SLIDES WIDE.",
    "DRIVE THROUGH CARS. -" STR(MODS_PHANTOM_PENALTY) " ARMOR."
};
static const char * const set_desc[NUM_CLASSES] = {
    "SET: FASTER RELOAD", "SET: +TOP SPEED", "SET: +" STR(MODS_SET_ARMOR) " ARMOR"
};
static const uint8_t class_pal[NUM_CLASSES] = { 5, 3, 4 };
static const char * const tune_names[NUM_TUNES] = { "ENGINE", "ARMOR", "TIRES", "AMMO" };
static const char * const tune_desc[NUM_TUNES] = {
    "MORE TOP SPEED.", "+" STR(CAR_PLATING_STEP) " ARMOR.", "SHARPER TURNS.",
    "+" STR(CAR_RACK_STEP) " OF EACH AMMO."
};
static const uint8_t tune_icon[NUM_TUNES] = { ICON_ENGINE, ICON_CLASS + CLASS_ARMOR, ICON_TIRES, ICON_AMMO };

void weapon_name(uint8_t id, char *out) BANKED {
    str_copy(out, weapon_names[id]);
}

void mod_name(uint8_t id, char *out) BANKED {
    str_copy(out, mod_names[id]);
}

void rival_weapons(uint8_t front, uint8_t rear, char *out) BANKED {
    uint8_t n = strlen(weapon_short[front]);
    str_copy(out, weapon_short[front]);
    out[n] = '+';
    str_copy(out + n + 1, weapon_short[rear]);
}

/* ---------------------------------------------------------------- your car */
static void draw_pips(uint8_t x, uint8_t y, uint8_t level) {
    uint8_t i;
    for (i = 0; i < MAX_TUNE_LEVEL; i++) {
        put_tile(x + i, y, i < level ? UI_PIP_FULL : UI_PIP_EMPTY);
        attr_rect(x + i, y, 1, 1, i < level ? 2 : 6);
    }
}

static void mod_row(uint8_t y, uint8_t slot) {
    uint8_t id = run.mods[slot], pal;
    if (id == NO_ITEM) {
        print(3, y, "EMPTY MOD SLOT");
        attr_rect(1, y, 19, 1, 6);
        return;
    }
    pal = class_pal[mod_class(id)];
    print(3, y, mod_names[id]);
    attr_rect(1, y, 19, 1, pal);
    put_icon(1, y, ICON_CLASS + mod_class(id), pal);
}

/* Names only, so it reads at a glance: everything bolted to the car. */
void car_sheet(uint8_t y) BANKED {
    uint8_t i, id;
    for (i = 0; i < 2; i++) {
        id = run.weapon[i];
        print(i ? 11 : 1, y, weapon_names[id]);
        attr_rect(i ? 11 : 1, y, 9, 1, 2);
        put_icon(i ? 10 : 0, y, ICON_WEAPON + id, 2);
    }
    y++;
    for (i = 0; i < NUM_TUNES; i++, y++) {
        put_icon(1, y, tune_icon[i], PAL_UI);
        print(3, y, tune_names[i]);
        draw_pips(10, y, run.tune[i]);
    }
    y++;
    for (i = 0; i < MAX_MODS; i++) mod_row(y++, i);
    y++;
    for (i = 0; i < NUM_CLASSES; i++)
        if (class_count(i) >= 2) {
            print(1, y, set_desc[i]);
            attr_rect(1, y, 19, 1, class_pal[i]);
        }
}

static void header(const char *s) {
    screen_off();
    cls();
    gfx_menu_palettes();
    print(0, 0, s);
    attr_rect(0, 0, 13, 1, 2);
}

/* Points at one of your mods, on rows from y, and says what it does under
   the list. Returns the slot on A, or NO_ITEM on B or any of `keys`. */
static uint8_t pick_mod(uint8_t y, uint8_t keys) {
    uint8_t slot = 0, count = 0;
    while (count < MAX_MODS && run.mods[count] != NO_ITEM) count++;
    fill_area(0, 13, 20, 1, UI_NEON);
    attr_rect(0, 13, 20, 1, 6);
    attr_rect(0, y, 1, MAX_MODS, 2);
    if (count) print_wrap(1, 14, 18, 2, mod_desc[run.mods[0]]);
    screen_on();
    for (;;) {
        if (count) put_tile(0, y + slot, UI_CURSOR);
        do { frame(); } while (!(joy_pressed & (J_UP | J_DOWN | J_A | J_B | J_START | keys)));
        if (joy_pressed & (J_B | J_START | keys)) return NO_ITEM;
        if (joy_pressed & J_A) return slot;
        if (!count) continue;
        put_tile(0, y + slot, 0);
        if (joy_pressed & J_UP) slot = slot ? slot - 1 : count - 1;
        else slot = slot + 1 < count ? slot + 1 : 0;
        fill_area(0, 14, 20, 2, 0);
        print_wrap(1, 14, 18, 2, mod_desc[run.mods[slot]]);
        sfx(SFX_MOVE);
    }
}

uint8_t my_car_screen(void) BANKED {
    header("MY CAR");
    car_sheet(1);
    print(0, 17, "B:BACK  SELECT:TITLE");
    pick_mod(7, J_SELECT);
    sfx(SFX_MOVE);
    return joy_pressed & J_SELECT ? quit_screen(0) : 0;
}

/* ---------------------------------------------------------------- the garage */
/* The shelf changes; the tune-ups under it never do. */
enum { ROW_GUN = 3, ROW_TUNE, ROW_RESTOCK = ROW_TUNE + NUM_TUNES, ROW_RACE, NUM_ROWS };
static const uint8_t row_y[NUM_ROWS] = { 1, 2, 3, 4, 6, 7, 8, 9, 11, 12 };
static uint8_t shelf[ROW_GUN + 1];      /* three mods and a weapon; NO_ITEM = sold */

uint8_t free_slot(void) BANKED {
    uint8_t i;
    for (i = 0; i < MAX_MODS; i++)
        if (run.mods[i] == NO_ITEM) return i;
    return NO_ITEM;
}

/* Half of the rolls look for a color you already own, so a build can come
   together inside one season. */
static uint8_t roll_mod(uint8_t start, uint8_t end) {
    uint8_t id, count = 0, want = NO_ITEM, pool[NUM_MODS];
    if (rng() & 1) {
        id = run.mods[rng_range(MAX_MODS)];
        if (id != NO_ITEM) want = mod_class(id);
    }
    for (;;) {
        for (id = start; id < end; id++) {
            if (has_mod(id) || id == shelf[0] || id == shelf[1] || id == shelf[2]) continue;
            if (want == NO_ITEM || mod_class(id) == want) pool[count++] = id;
        }
        if (count) return pool[rng_range(count)];
        want = NO_ITEM;
    }
}

/* Always something to afford, something to save for, and a wild card. */
static void stock_shelf(void) {
    memset(shelf, NO_ITEM, sizeof(shelf));
    shelf[0] = roll_mod(0, MOD_FIRST_RARE);
    shelf[1] = run.won ? run.won - 1 : roll_mod(0, NUM_MODS);
    shelf[2] = roll_mod(MOD_FIRST_RARE, NUM_MODS);
    do shelf[ROW_GUN] = rng_range(NUM_WEAPONS);
    while (run.weapon[WEAPON_SLOT(shelf[ROW_GUN])] == shelf[ROW_GUN]);
}

static uint8_t price(uint8_t row) {
    uint8_t id = shelf[row];
    if (row == 1 && run.won) return 0;      /* yours already: you won it */
    if (row < ROW_GUN) return id < MOD_FIRST_RARE ? PRICE_COMMON : id < MOD_FIRST_RISKY ? PRICE_RARE : PRICE_RISKY;
    if (row == ROW_GUN) return WEAPON_SLOT(id) == FRONT ? PRICE_GUN : PRICE_DROP;
    if (row == ROW_RESTOCK) return PRICE_RESTOCK;
    return PRICE_TUNE + run.tune[row - ROW_TUNE] * PRICE_TUNE_STEP;
}

/* Sold, or tuned as far as it goes. */
static uint8_t gone(uint8_t row) {
    if (row <= ROW_GUN) return shelf[row] == NO_ITEM;
    if (row < ROW_RESTOCK) return run.tune[row - ROW_TUNE] == MAX_TUNE_LEVEL;
    return 0;
}

static void draw_cred(void) {
    put_tile(15, 0, UI_CRED);
    print_num(16, 0, run.cred, 4);
    attr_rect(15, 0, 5, 1, 4);
}

static void draw_row(uint8_t row, uint8_t sel, uint8_t again) {
    uint8_t y = row_y[row], icon = ICON_RACE, pal = PAL_UI, can;
    const char *name = again ? "RACE AGAIN" : "NEXT RACE";
    fill_area(0, y, 20, 1, 0);
    if (gone(row) && row <= ROW_GUN) {
        print(3, y, "SOLD");
        attr_rect(0, y, 20, 1, 6);
        if (sel) put_tile(0, y, UI_CURSOR);
        return;
    }
    if (row < ROW_GUN) {
        name = mod_names[shelf[row]];
        icon = ICON_CLASS + mod_class(shelf[row]);
        pal = class_pal[mod_class(shelf[row])];
    } else if (row == ROW_GUN) {
        name = weapon_names[shelf[row]];
        icon = ICON_WEAPON + shelf[row];
        pal = 2;
    } else if (row < ROW_RESTOCK) {
        name = tune_names[row - ROW_TUNE];
        icon = tune_icon[row - ROW_TUNE];
    } else if (row == ROW_RESTOCK) {
        name = "NEW STOCK";
        icon = ICON_RESTOCK;
    }
    can = row == ROW_RACE || (!gone(row) && run.cred >= price(row));
    attr_rect(0, y, 20, 1, can ? pal : 6);
    print(3, y, name);
    put_icon(1, y, icon, can ? pal : 6);
    if (row >= ROW_TUNE && row < ROW_RESTOCK) draw_pips(10, y, run.tune[row - ROW_TUNE]);
    if (row == ROW_RACE) attr_rect(3, y, 10, 1, 2);
    else if (gone(row)) print(17, y, "MAX");
    else if (!price(row)) {
        print(17, y, "WON");
        attr_rect(17, y, 3, 1, 4);
    }
    else {
        print_num(17, y, price(row), 3);
        if (can) attr_rect(17, y, 3, 1, 4);
    }
    attr_rect(0, y, 1, 1, 2);
    if (sel) put_tile(0, y, UI_CURSOR);
}

static void describe(uint8_t row) {
    uint8_t id = shelf[row <= ROW_GUN ? row : 0];
    fill_area(0, 14, 20, 2, 0);
    attr_rect(0, 14, 20, 2, PAL_UI);
    if (row == ROW_RACE) race_tip(14);
    if (row >= ROW_RESTOCK || gone(row)) return;
    if (row < ROW_GUN) print_wrap(1, 14, 18, 2, mod_desc[id]);
    else if (row == ROW_GUN) {
        print(1, 14, weapon_desc[id]);
        print(1, 15, "REPLACES");
        print(10, 15, weapon_names[run.weapon[WEAPON_SLOT(id)]]);
        attr_rect(1, 15, 19, 1, 6);
    } else print(1, 14, tune_desc[row - ROW_TUNE]);
}

static void draw_shop(uint8_t sel, uint8_t again) {
    uint8_t i;
    header("GARAGE");
    draw_cred();
    fill_area(7, 0, 7, 1, UI_NEON);
    fill_area(0, 13, 20, 1, UI_NEON);
    attr_rect(7, 0, 7, 1, 6);
    attr_rect(0, 13, 20, 1, 6);
    for (i = 0; i < NUM_ROWS; i++) draw_row(i, i == sel, again);
    describe(sel);
    print(0, 17, "A:BUY       B:MY CAR");
    screen_on();
}

/* Slots full: choose which mod comes off. B backs out and nothing is spent. */
static uint8_t swap_slot(uint8_t incoming, uint8_t leaving) {
    uint8_t i;
    header(leaving ? "YOU WON THIS" : "SWAP A MOD");
    print(3, 2, mod_names[incoming]);
    put_icon(1, 2, ICON_CLASS + mod_class(incoming), class_pal[mod_class(incoming)]);
    attr_rect(3, 2, 17, 1, class_pal[mod_class(incoming)]);
    print_wrap(3, 3, 17, 2, mod_desc[incoming]);
    print(0, 6, "TAKE OFF:");
    attr_rect(0, 6, 20, 1, 6);
    for (i = 0; i < MAX_MODS; i++) mod_row(7 + i, i);
    print(0, 17, leaving ? "A:SWAP    B:LEAVE IT" : "A:SWAP        B:BACK");
    return pick_mod(7, 0);
}

/* Returns 0 if the player backed out of a swap. */
static uint8_t buy(uint8_t row) {
    uint8_t slot, cost = price(row), id;
    if (row < ROW_GUN) {
        id = shelf[row];
        slot = free_slot();
        if (slot == NO_ITEM) slot = swap_slot(id, 0);
        if (slot == NO_ITEM) return 0;
        run.mods[slot] = id;
        shelf[row] = NO_ITEM;
        if (row == 1) run.won = 0;
    } else if (row == ROW_GUN) {
        id = shelf[row];
        run.weapon[WEAPON_SLOT(id)] = id;
        shelf[row] = NO_ITEM;
    } else if (row == ROW_RESTOCK) stock_shelf();
    else run.tune[row - ROW_TUNE]++;
    run.cred -= cost;
    return 1;
}

void garage_screen(uint8_t again) BANKED {
    uint8_t sel = 0, old;
    if (!shelf_kept(shelf)) stock_shelf();
    music_play(SONG_SHOP);
    draw_shop(sel, again);
    for (;;) {
        frame();
        if (joy_pressed & (J_UP | J_DOWN)) {
            old = sel;
            if (joy_pressed & J_UP) sel = sel ? sel - 1 : NUM_ROWS - 1;
            else sel = sel + 1 < NUM_ROWS ? sel + 1 : 0;
            put_tile(0, row_y[old], 0);
            put_tile(0, row_y[sel], UI_CURSOR);
            describe(sel);
            sfx(SFX_MOVE);
        } else if (joy_pressed & J_B) {
            sfx(SFX_MOVE);
            if (my_car_screen()) { shelf_keep(shelf); return; }
            draw_shop(sel, again);
        } else if (joy_pressed & J_A) {
            if (sel == ROW_RACE) {
                sfx(SFX_OK);
                if (run.won) {          /* nobody forgets a prize on the shelf */
                    old = swap_slot(run.won - 1, 1);
                    if (old != NO_ITEM) { run.mods[old] = run.won - 1; sfx(SFX_BUY); }
                    run.won = 0;
                }
                return;
            }
            if (gone(sel) || run.cred < price(sel)) { sfx(SFX_DENY); continue; }
            sfx(buy(sel) ? SFX_BUY : SFX_MOVE);
            draw_shop(sel, again);
        }
    }
}

/* ---------------------------------------------------------------- dares */
/* Two rivals on the grid each dare you to do something. One puts up Cred, the
   other a rare part. Nothing is paid up front, so an empty wallet after the
   garage never locks you out. You can always say no. */
#define NO_LINK_TRACK 4
#define DARE_ROW(n) ((n) == 1 ? 6 : 10)     /* where each dare's goal sits */

static const char * const dare_names[] = {
    "LEAD EVERY LAP", "WRECK " STR(DARE_WRECK_GOAL) " CARS", STR(DARE_LUCKY_GOAL) " LUCKY STRIKES",
    "LINK " STR(DARE_SLIDE_GOAL) " SLIDES", "DON'T GET WRECKED", "WIN WITH NO GUN", "WIN WITH NO TURBO"
};
/* The rule or the trick behind each one. At most two rows of 18. */
static const char * const dare_hints[] = {
    "CROSS THE LINE FIRST EVERY LAP.", "3 WRECKS BRING THE ENFORCER.", "GO FAST. SPEED BRINGS LUCK.",
    "LET GO ON GOLD, THEN SLIDE AGAIN.", "ONE WRECK AND IT'S OVER.", "FINISH 1ST. DON'T PRESS B.",
    "FINISH 1ST. DON'T PRESS UP."
};
static const uint8_t dare_pays[] = {
    DARE_PAY_LEAD, DARE_PAY_WRECKS, DARE_PAY_LUCKY, DARE_PAY_SLIDES, DARE_PAY_SAFE, DARE_PAY_NO_GUN, DARE_PAY_NO_TURBO
};
/* What each rival is proud of. */
static const uint8_t rival_dares[NUM_RIVALS][2] = {
    { DARE_SLIDES, DARE_LEAD },        /* Sable */
    { DARE_WRECKS, DARE_SAFE },         /* Razor */
    { DARE_LUCKY, DARE_NO_TURBO },      /* Jinx */
    { DARE_SAFE, DARE_NO_GUN },         /* Kage */
    { DARE_LEAD, DARE_NO_TURBO },      /* Blitz */
    { DARE_LEAD, DARE_LEAD }          /* Zero never dares anyone */
};
static uint8_t offer_who[2], offer[2], offer_part;

void dare_name(uint8_t dare, char *out) BANKED {
    str_copy(out, dare_names[dare - DARE_LEAD]);
}

void roll_dares(void) BANKED {
    uint8_t i = rng_range(3), j = rng_range(2);
    offer_who[0] = race_rival[i];
    offer_who[1] = race_rival[(i + 1 + j) % 3];
    do {
        for (i = 0; i < 2; i++) {
            offer[i] = rival_dares[offer_who[i]][rng() & 1];
            /* Arcology Ring's corners are too far apart to link three. */
            if (offer[i] == DARE_SLIDES && TRACK_ID(run.track[run.race]) == NO_LINK_TRACK) offer[i] = DARE_LEAD;
        }
    } while (offer[1] == offer[0]);
    memset(shelf, NO_ITEM, sizeof(shelf));
    offer_part = roll_mod(MOD_FIRST_RARE, NUM_MODS);
}

static void draw_dare(uint8_t n) {
    uint8_t y = DARE_ROW(n), pal = class_pal[mod_class(offer_part)];
    rival_name(offer_who[n - 1], strbuf);
    print(2, y - 1, strbuf);
    print(3 + strlen(strbuf), y - 1, "DARES YOU:");
    attr_rect(0, y - 1, 20, 1, 6);
    print(2, y, dare_names[offer[n - 1] - DARE_LEAD]);
    print(2, y + 1, "WIN");
    attr_rect(2, y + 1, 18, 1, 4);
    if (n == 1) {
        print_num(6, y + 1, dare_pays[offer[0] - DARE_LEAD], 1);
        print(11, y + 1, "LOSE " STR(DARE_LOSE));
        attr_rect(11, y + 1, 9, 1, 5);
    } else {
        print(8, y + 1, mod_names[offer_part]);
        attr_rect(6, y + 1, 14, 1, pal);
        put_icon(6, y + 1, ICON_CLASS + mod_class(offer_part), pal);
        print(2, y + 2, "LOSE " STR(DARE_LOSE_PART));
        attr_rect(2, y + 2, 9, 1, 5);
    }
}

uint8_t dare_screen(void) BANKED {
    static const uint8_t rows[3] = { 3, DARE_ROW(1), DARE_ROW(2) };
    uint8_t sel = 0, i;
    header("ANY DARES?");
    draw_cred();
    fill_area(0, 1, 20, 1, UI_NEON);
    fill_area(0, 13, 20, 1, UI_NEON);
    attr_rect(0, 1, 20, 1, 6);
    attr_rect(0, 13, 20, 1, 6);
    print(2, 3, "NO. JUST RACE");
    draw_dare(1);
    draw_dare(2);
    print(0, 17, "A:PICK        B:BACK");
    for (;;) {
        for (i = 0; i < 3; i++) {
            put_tile(0, rows[i], i == sel ? UI_CURSOR : 0);
            attr_rect(0, rows[i], 20, 1, i == sel ? 2 : PAL_UI);
        }
        fill_area(0, 14, 20, 2, 0);
        if (sel) print_wrap(1, 14, 18, 2, sel == 2 ? mod_desc[offer_part] : dare_hints[offer[0] - DARE_LEAD]);
        screen_on();
        do { frame(); } while (!(joy_pressed & (J_UP | J_DOWN | J_A | J_B | J_START)));
        if (joy_pressed & J_B) { sfx(SFX_MOVE); return 0; }
        if (joy_pressed & (J_A | J_START)) break;
        if (joy_pressed & J_UP) sel = sel ? sel - 1 : 2;
        else sel = sel < 2 ? sel + 1 : 0;
        sfx(SFX_MOVE);
    }
    if (sel) {
        run.bet = offer[sel - 1];
        dare_pay = sel == 1 ? dare_pays[offer[0] - DARE_LEAD] : 0;
        dare_part = sel == 2 ? offer_part : NO_ITEM;
    }
    sfx(SFX_OK);
    return 1;
}
