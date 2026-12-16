/* Item names, the garage, Static's black market, and getting busted. */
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
    "FAST FORWARD SHOTS. " STR(BLASTER_DAMAGE) " DAMAGE.",
    "HOMES ON CARS AHEAD. " STR(MISSILE_DAMAGE) " DAMAGE.",
    "DROP BEHIND YOU. " STR(MINES_DAMAGE) " DAMAGE.",
    "NEARBY: -" STR(EMP_DAMAGE) " HP. CANCEL BOOST.",
    "DROP BEHIND. RIVALS SPIN OUT.",
    "PIERCES CARS. " STR(RAIL_DAMAGE) " DAMAGE.",
};
static const char * const mod_names[NUM_MODS] = {
    "SCRAP MAGNET", "OVERCLOCK", "RICOCHET", "GHOST PLATING", "JAMMER", "NITRO TANK",
    "AMMO MAGNET", "SPIKE RAM", "LEECH ROUNDS", "SLIPSTREAM", "AUTO-REPAIR", "BOUNTY CHIP",
    "GLASS CANNON", "OVERDRIVE", "BLOOD MONEY", "PHANTOM"
};
static const char * const mod_desc[NUM_MODS] = {
    "WRECKS REPAIR " STR(MODS_SCRAP_REPAIR) " ARMOR.",
    "HITS GIVE +" STR(MODS_OVERCLOCK_BOOST) " BOOST.",
    "SHOTS BOUNCE OFF WALLS.",
    "IGNORE FIRST HIT EACH LAP.",
    "MISSILES CANNOT LOCK ON.",
    "BOOST CAPACITY: " STR(MODS_NITRO_CAPACITY) ".",
    "CRATE AMMO X" STR(MODS_MAGNET_MULTIPLIER) ".",
    "RAM FOR " STR(MODS_RAM_DAMAGE) " DAMAGE.",
    "HITS REPAIR " STR(MODS_LEECH_REPAIR) " ARMOR.",
    "TAILGATE TO CHARGE BOOST.",
    "REPAIR " STR(MODS_LAP_REPAIR) " ARMOR PER LAP.",
    "+" STR(MODS_BOUNTY_PERCENT) "% WRECK CRED.",
    "DEAL AND TAKE X" STR(MODS_GLASS_MULTIPLIER) " DAMAGE.",
    "FASTER. WIDE DRIFT, SLOW COAST.",
    "PLACE CRED X" STR(MODS_BLOOD_MULTIPLIER) ". +1 HEAT/RACE.",
    "PHASE. NO LOCK. -" STR(MODS_PHANTOM_PENALTY) " ARMOR.",
};
static const char * const chassis_names[NUM_CHASSIS] = { "ENGINE", "PLATING", "TIRES", "AMMO RACK" };
static const char * const chassis_desc[NUM_CHASSIS] = {
    "MORE TOP SPEED.", "+" STR(CAR_PLATING_STEP) " MAX ARMOR.", "SHARPER STEERING.", "+" STR(CAR_RACK_STEP) " MAX AMMO."
};
static const uint16_t chassis_price[MAX_CHASSIS_LEVEL] = { PRICES_LEVEL1, PRICES_LEVEL2, PRICES_LEVEL3 };
static const uint16_t weapon_price[NUM_WEAPONS] = WEAPON_PRICE_INIT;

enum { K_CHASSIS, K_MOD, K_WEAPON, K_INSURANCE, K_SOLD };

typedef struct {
    uint8_t kind, id;
    uint16_t price;
} Offer;

static Offer offers[8];
static uint8_t num_offers;

void weapon_name(uint8_t id, char *out) BANKED {
    if (id >= NUM_WEAPONS) { str_copy(out, "NONE"); return; }
    str_copy(out, weapon_names[id]);
}

void mod_name(uint8_t id, char *out) BANKED {
    str_copy(out, mod_names[id]);
}

/* Four compact rows shared by all three screens. Expanded views
   also identify each numbered slot, including gaps after a bust. */
void car_status(uint8_t y, uint8_t mode) BANKED {
    uint8_t i, count = 0, id;
    print(0, y, "FRONT");
    print(0, y + 1, "REAR");
    print(6, y, weapon_names[run.weapon[FRONT]]);
    print(6, y + 1, weapon_names[run.weapon[REAR]]);
    attr_rect(6, y, 10, 2, 4);
    print(0, y + 2, "ENG0 ARM0 TIR0 RCK0");
    for (i = 0; i < NUM_CHASSIS; i++)
        put_tile(3 + 5 * i, y + 2, '0' - 32 + run.chassis[i]);
    print(0, y + 3, "MODS:0/3");
    for (i = 0; i < MAX_MODS; i++) {
        id = run.mods[i];
        if (id != NO_ITEM) count++;
        print(9 + 4 * i, y + 3, "[ ]");
        put_tile(10 + 4 * i, y + 3, '1' - 32 + i);
        attr_rect(9 + 4 * i, y + 3, 3, 1, id == NO_ITEM ? 6 : id >= MOD_GLASS ? 5 : 2);
    }
    put_tile(5, y + 3, '0' - 32 + count);
    if (mode == STATUS_GARAGE) return;
    y += 4;
    for (i = 0; i < MAX_MODS; i++) {
        id = run.mods[i];
        print(0, y, "[ ]");
        put_tile(1, y, '1' - 32 + i);
        print(4, y, id == NO_ITEM ? "EMPTY" : mod_names[id]);
        attr_rect(0, y, 20, 1, id == NO_ITEM ? 6 : id >= MOD_GLASS ? 5 : 2);
        if (mode == STATUS_PAUSE && id != NO_ITEM) print_wrap(0, y + 1, 20, 2, mod_desc[id]);
        y += mode == STATUS_PAUSE ? 3 : 1;
    }
}

static uint8_t owned_weapon(uint8_t id) {
    return run.weapon[0] == id || run.weapon[1] == id;
}

uint8_t random_common_mod(void) BANKED {
    uint8_t tries, m;
    for (tries = 0; tries < 30; tries++) {
        m = rng_range(NUM_COMMON_MODS);
        if (!has_mod(m)) return m;
    }
    return NO_ITEM;
}

static uint8_t free_mod_slot(void) {
    uint8_t i;
    for (i = 0; i < MAX_MODS; i++)
        if (run.mods[i] == NO_ITEM) return i;
    return NO_ITEM;
}

/* ---------------------------------------------------------------- shop list UI */
static void offer_name(const Offer *o, char *out) {
    switch (o->kind) {
    case K_CHASSIS:   str_copy(out, chassis_names[o->id]); break;
    case K_MOD:       str_copy(out, mod_names[o->id]); break;
    case K_WEAPON:    str_copy(out, weapon_names[o->id]); break;
    case K_INSURANCE: str_copy(out, "PIT INSURANCE"); break;
    default:          str_copy(out, "SOLD"); break;
    }
}

static const char *offer_desc(const Offer *o) {
    switch (o->kind) {
    case K_CHASSIS:   return chassis_desc[o->id];
    case K_MOD:       return mod_desc[o->id];
    case K_WEAPON:    return weapon_desc[o->id];
    case K_INSURANCE: return "REMOVE ONE STRIKE FROM YOUR RECORD.";
    }
    return "";
}

static uint8_t offer_available(const Offer *o) {
    switch (o->kind) {
    case K_CHASSIS:   return run.chassis[o->id] < MAX_CHASSIS_LEVEL;
    case K_MOD:       return !has_mod(o->id);
    case K_WEAPON:    return !owned_weapon(o->id);
    case K_INSURANCE: return run.strikes > 0;
    }
    return 0;
}

static void draw_cred(void) {
    print(10, 1, "CRED");
    put_tile(15, 1, UI_CRED);
    print_num(16, 1, run.cred, 4);
    attr_rect(15, 1, 5, 1, 4);
}

static void draw_heat(void) {
    uint8_t i;
    print(0, 1, "HEAT");
    for (i = 0; i < MAX_HEAT; i++) put_tile(4 + i, 1, i < run.heat ? UI_HEAT : UI_PIP_EMPTY);
    attr_rect(4, 1, 5, 1, 5);
}

static void draw_offers(uint8_t y) {
    uint8_t i;
    Offer *o;
    for (i = 0; i < num_offers; i++) {
        o = &offers[i];
        fill_area(1, y + i, 19, 1, 0);
        offer_name(o, strbuf);
        print(2, y + i, strbuf);
        if (o->kind == K_CHASSIS && run.chassis[o->id] >= MAX_CHASSIS_LEVEL) {
            print(15, y + i, "MAX");
        } else if (o->kind != K_SOLD) {
            if (o->kind == K_CHASSIS) {
                put_tile(12, y + i, '0' - 32 + run.chassis[o->id] + 1);
            }
            put_tile(15, y + i, UI_CRED);
            print_num(16, y + i, o->price, 3);
        }
    }
    fill_area(1, y + num_offers, 19, 1, 0);
    print(2, y + num_offers, "LEAVE");
}

static void show_desc(uint8_t sel) {
    Offer *o = &offers[sel];
    uint8_t slot;
    fill_area(0, 14, 20, 3, 0);
    attr_rect(0, 14, 20, 3, PAL_UI);
    if (sel == num_offers || o->kind == K_SOLD) return;
    attr_rect(0, 14, 20, 1, 3);
    if (o->kind == K_WEAPON) {
        slot = WEAPON_SLOT(o->id);
        print(0, 14, slot == FRONT ? "[FRONT]OUT:" : "[REAR] OUT:");
        print(11, 14, weapon_names[run.weapon[slot]]);
    } else if (o->kind == K_MOD) {
        print(0, 14, o->id >= MOD_GLASS ? "[MOD] [CURSE]" :
              free_mod_slot() == NO_ITEM ? "[MOD] SWAP REQUIRED" : "[MOD] FREE SLOT");
        if (o->id >= MOD_GLASS) attr_rect(0, 14, 20, 1, 5);
    } else print(0, 14, o->kind == K_CHASSIS ? "[CHASSIS]" : "[SERVICE]");
    print_wrap(0, 15, 20, 2, offer_desc(o));
}

static void confirm_warning(void) {
    fill_area(0, 17, 20, 1, 0);
    print(7, 17, "A:OK");
    attr_rect(0, 17, 20, 1, 2);
    wait_frames(15);
    do { frame(); } while (!(joy_pressed & J_A));
}

static void message(const char *s) {
    fill_area(0, 14, 20, 3, 0);
    attr_rect(0, 14, 20, 3, 5);
    print_wrap(0, 14, 20, 3, s);
    confirm_warning();
}

/* Use only rows 9..17 so a story portrait or the market stays intact. */
static uint8_t pick_mod_slot(uint8_t incoming) {
    uint8_t sel = 0, old = NO_ITEM;
    fill_area(0, 9, 20, 9, 0);
    attr_rect(0, 9, 20, 9, PAL_UI);
    print(0, 9, "IN:");
    print(4, 9, mod_names[incoming]);
    attr_rect(0, 9, 20, 1, incoming >= MOD_GLASS ? 5 : 4);
    print_wrap(0, 10, 20, 2, mod_desc[incoming]);
    print(0, 16, "UP/DOWN:CHOOSE SLOT");
    print(0, 17, "A:REPLACE  B:CANCEL");
    for (;;) {
        if (sel != old) {
            fill_area(0, 13, 20, 3, 0);
            print(0, 13, "OUT[ ]");
            put_tile(4, 13, '1' - 32 + sel);
            print(7, 13, mod_names[run.mods[sel]]);
            attr_rect(0, 13, 20, 1, 2);
            print_wrap(0, 14, 20, 2, mod_desc[run.mods[sel]]);
            old = sel;
        }
        frame();
        if (joy_pressed & J_B) return NO_ITEM;
        if (joy_pressed & J_A) return sel;
        if (joy_pressed & J_UP) sel = sel ? sel - 1 : MAX_MODS - 1;
        if (joy_pressed & J_DOWN) sel = sel + 1 < MAX_MODS ? sel + 1 : 0;
        if (sel != old) sfx(SFX_MOVE);
    }
}

uint8_t give_mod(uint8_t id) BANKED {
    uint8_t slot = free_mod_slot();
    if (id == NO_ITEM || has_mod(id)) return 0;
    if (id >= MOD_GLASS) {
        fill_area(0, 14, 20, 3, 0);
        attr_rect(0, 14, 20, 3, 5);
        print(0, 14, "[CURSE]");
        print(7, 14, mod_names[id]);
        print_wrap(0, 15, 20, 2, mod_desc[id]);
        confirm_warning();
    }
    if (slot == NO_ITEM) slot = pick_mod_slot(id);
    if (slot == NO_ITEM) return 0;
    run.mods[slot] = id;
    return 1;
}

/* Applies a purchase. Returns 1 if it went through. */
static uint8_t buy(Offer *o) {
    if (!offer_available(o) || o->kind == K_SOLD) { sfx(SFX_DENY); return 0; }
    if (run.cred < o->price) { sfx(SFX_DENY); message("NOT ENOUGH CRED."); return 0; }
    switch (o->kind) {
    case K_CHASSIS:
        run.chassis[o->id]++;
        break;
    case K_MOD:
        if (!give_mod(o->id)) return 0;
        o->kind = K_SOLD;
        break;
    case K_WEAPON:
        run.weapon[WEAPON_SLOT(o->id)] = o->id;
        o->kind = K_SOLD;
        break;
    case K_INSURANCE:
        run.strikes--;
        break;
    }
    run.cred -= o->price;
    sfx(SFX_BUY);
    return 1;
}

static uint16_t discount(uint16_t price, uint8_t faction, uint8_t pct_off) {
    if (run.faction[faction] >= 3) price -= price * pct_off / 100;
    return price;
}

static void reprice_chassis(void) {
    uint8_t i;
    for (i = 0; i < num_offers; i++)
        if (offers[i].kind == K_CHASSIS && run.chassis[offers[i].id] < MAX_CHASSIS_LEVEL)
            offers[i].price = discount(chassis_price[run.chassis[offers[i].id]], FAC_CORP, 20);
}

/* Shared buy loop for the garage and the black market. */
static void shop_loop(uint8_t y, uint8_t black_market) {
    uint8_t sel = 0, old = 0xFF;

    for (;;) {
        if (sel != old) {
            if (old == NO_ITEM) {
                fill_area(0, 9, 20, 9, 0);
                attr_rect(0, 9, 20, 9, PAL_UI);
                draw_cred();
                if (black_market) draw_heat();
                else {
                    fill_area(0, 2, 20, 4, 0);
                    car_status(2, STATUS_GARAGE);
                    print_num(3, 1, player_armor(), 2);
                }
                draw_offers(y);
                print(0, 17, "A:BUY  B:LEAVE");
                attr_rect(0, 17, 20, 1, 6);
            } else {
                put_tile(1, y + old, 0);
                attr_rect(2, y + old, 18, 1, PAL_UI);
            }
            put_tile(1, y + sel, UI_CURSOR);
            attr_rect(2, y + sel, 18, 1, 2);
            show_desc(sel);
            old = sel;
        }
        frame();
        if (joy_pressed & J_UP) { sel = sel ? sel - 1 : num_offers; sfx(SFX_MOVE); continue; }
        if (joy_pressed & J_DOWN) { sel = sel < num_offers ? sel + 1 : 0; sfx(SFX_MOVE); continue; }
        if (joy_pressed & J_B) { sfx(SFX_DENY); return; }
        if (joy_pressed & (J_A | J_START)) {
            if (sel == num_offers) { sfx(SFX_OK); return; }
            if (buy(&offers[sel])) {
                if (black_market) {
                    /* Restore the list after the comparison and show the
                       actual balance and heat while awaiting confirmation. */
                    fill_area(0, 9, 20, 5, 0);
                    attr_rect(0, 9, 20, 5, PAL_UI);
                    draw_offers(y);
                    draw_cred();
                    if (run.heat == MAX_HEAT) {
                        message("HEAT MAX! EXPECT A BUST AT THE HUB.");
                    } else if (!(run.faction[FAC_NET] >= 3 && (rng() & 1))) {
                        run.heat++;
                        draw_heat();
                        message("DEAL DONE. HEAT +1. DON'T GET CAUGHT.");
                    } else {
                        message("GHOSTWIRE SCRUBBED THE RECORDS. NO HEAT.");
                    }
                } else {
                    reprice_chassis();
                }
            }
            old = NO_ITEM;
        }
    }
}

/* ---------------------------------------------------------------- garage */
void garage_screen(void) BANKED {
    uint8_t i, w;
    screen_off();
    cls();
    gfx_menu_palettes();
    fill_area(0, 0, 20, 1, UI_NEON);
    print(7, 0, "GARAGE");
    attr_rect(0, 0, 20, 1, 3);
    attr_rect(7, 0, 6, 1, 2);
    draw_cred();
    print(0, 1, "HP");

    num_offers = 0;
    for (i = 0; i < NUM_CHASSIS; i++) {
        offers[num_offers].kind = K_CHASSIS;
        offers[num_offers].id = i;
        num_offers++;
    }
    reprice_chassis();
    i = random_common_mod();
    if (i != NO_ITEM) {
        offers[num_offers].kind = K_MOD;
        offers[num_offers].id = i;
        offers[num_offers].price = discount(PRICES_COMMON, FAC_CORP, 20);
        num_offers++;
    }
    do { w = rng_range(W_RAIL); } while (owned_weapon(w));
    offers[num_offers].kind = K_WEAPON;
    offers[num_offers].id = w;
    offers[num_offers].price = discount(weapon_price[w], FAC_CORP, 20);
    num_offers++;
    if (run.strikes) {
        offers[num_offers].kind = K_INSURANCE;
        offers[num_offers].id = 0;
        offers[num_offers].price = discount(PRICES_INSURANCE, FAC_CORP, 20);
        num_offers++;
    }
    music_play(SONG_SHOP);
    screen_on();
    shop_loop(6, 0);
}

/* ---------------------------------------------------------------- black market */
void black_market_screen(void) BANKED {
    uint8_t tries, k, id, dup, j;
    screen_off();
    cls();
    gfx_menu_palettes();
    gfx_portrait(P_STATIC, 1, 3);
    fill_area(0, 0, 20, 1, UI_NEON);
    print(4, 0, "BLACK MARKET");
    attr_rect(0, 0, 20, 1, 3);
    attr_rect(4, 0, 12, 1, 2);
    draw_heat();
    draw_cred();
    print(8, 3, "STATIC:");
    attr_rect(8, 3, 7, 1, 4);
    print_wrap(8, 4, 12, 5, run.heat >= 3 ? "CORPS ARE SNIFFING AROUND. BUY QUICK." : "PSST. STUFF THE GARAGE WON'T SELL YOU.");

    num_offers = 0;
    for (tries = 0; tries < 40 && num_offers < 3; tries++) {
        k = rng_range(10);
        if (k < 5) { /* cursed black market mod */
            id = MOD_GLASS + rng_range(4);
            if (has_mod(id)) continue;
            offers[num_offers].kind = K_MOD;
            offers[num_offers].id = id;
            offers[num_offers].price = PRICES_CURSE;
        } else if (k < 7) { /* rail gun */
            if (owned_weapon(W_RAIL)) continue;
            offers[num_offers].kind = K_WEAPON;
            offers[num_offers].id = W_RAIL;
            offers[num_offers].price = weapon_price[W_RAIL];
        } else { /* cheap common mod */
            id = random_common_mod();
            if (id == NO_ITEM) continue;
            offers[num_offers].kind = K_MOD;
            offers[num_offers].id = id;
            offers[num_offers].price = PRICES_DISCOUNT_MOD;
        }
        dup = 0;
        for (j = 0; j < num_offers; j++)
            if (offers[j].kind == offers[num_offers].kind && offers[j].id == offers[num_offers].id) dup = 1;
        if (dup) continue;
        offers[num_offers].price = discount(offers[num_offers].price, FAC_GANG, 25);
        num_offers++;
    }
    music_play(SONG_STORY);
    screen_on();
    shop_loop(9, 1);
}

/* ---------------------------------------------------------------- busted */
void bust_screen(void) BANKED {
    uint8_t sel, n, can_fine, can_mod, sato, slot;
    screen_off();
    cls();
    gfx_menu_palettes();
    gfx_portrait(P_SATO, 1, 2);
    fill_area(0, 0, 20, 1, UI_NEON);
    print(6, 0, "BUSTED!");
    attr_rect(0, 0, 20, 1, 5);
    print(8, 2, "KUROGANE");
    print(8, 3, "ENFORCERS");
    attr_rect(8, 2, 10, 2, 5);
    print_wrap(1, 9, 18, 3, "YOUR HEAT HIT 5. ENFORCERS BOX IN YOUR CAR. CHOOSE:");
    can_fine = run.cred >= PRICES_FINE;
    can_mod = run.mods[0] != NO_ITEM || run.mods[1] != NO_ITEM || run.mods[2] != NO_ITEM;
    sato = run.faction[FAC_CORP] >= 3;
    print(2, 12, "PAY " STR(PRICES_FINE) " FINE");
    if (!can_fine) attr_rect(2, 12, 17, 1, 6);
    print(2, 13, "GIVE UP A MOD");
    if (!can_mod) attr_rect(2, 13, 17, 1, 6);
    print(2, 14, "RUN THE GAUNTLET");
    n = 3;
    if (sato) { print(2, 15, "CALL SATO"); n = 4; }
    music_play(SONG_BOSS);
    screen_on();
    for (;;) {
        sel = menu_select(1, 12, n, 2);
        if (sel == 0 && can_fine) {
            run.cred -= PRICES_FINE;
            run.heat = 2;
            break;
        }
        if (sel == 1 && can_mod) {
            do { slot = rng_range(MAX_MODS); } while (run.mods[slot] == NO_ITEM);
            run.mods[slot] = NO_ITEM;
            run.heat = 2;
            break;
        }
        if (sel == 2) {
            run.flags |= FLAG_GAUNTLET;
            break;
        }
        if (sel == 3 && sato) {
            run.heat = 1;
            run.faction[FAC_CORP] -= 2;
            break;
        }
        sfx(SFX_DENY);
    }
    fill_area(0, 9, 20, 8, 0);
    attr_rect(0, 9, 20, 8, PAL_UI);
    if (sel == 0) print_wrap(1, 10, 18, 4, "YOU PAY UP. THE ENFORCERS LAUGH AND LET YOU GO. HEAT 2.");
    else if (sel == 1) print_wrap(1, 10, 18, 4, "THEY RIP A MOD OUT OF YOUR CAR AS EVIDENCE. HEAT 2.");
    else if (sel == 2) print_wrap(1, 10, 18, 5, "YOU FLOOR IT. NEXT RACE, AN ARMORED ENFORCER HUNTS YOU. FINISH TOP 2 TO GO CLEAN.");
    else print_wrap(1, 10, 18, 4, "SATO MAKES A CALL. 'YOU OWE ME, RACER.' HEAT 1.");
    confirm_warning();
    sfx(SFX_OK);
}
