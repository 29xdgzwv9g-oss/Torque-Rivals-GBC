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
    "FAST FORWARD SHOTS. 2 DAMAGE.",
    "HOMES ON RIVALS AHEAD. 4 DAMAGE.",
    "DROP BEHIND YOU. 4 DAMAGE.",
    "SHOCKS CARS NEAR YOU AND KILLS THEIR BOOST.",
    "DROP BEHIND. RIVALS SPIN OUT.",
    "PIERCES THROUGH CARS. 5 DAMAGE.",
};
static const char * const mod_names[NUM_MODS] = {
    "SCRAP MAGNET", "OVERCLOCK", "RICOCHET", "GHOST PLATING", "JAMMER", "NITRO TANK",
    "AMMO MAGNET", "SPIKE RAM", "LEECH ROUNDS", "SLIPSTREAM", "AUTO-REPAIR", "BOUNTY CHIP",
    "GLASS CANNON", "OVERDRIVE", "BLOOD MONEY", "PHANTOM DRIVE"
};
static const char * const mod_desc[NUM_MODS] = {
    "WRECKING A RIVAL REPAIRS 4 ARMOR.",
    "HITTING RIVALS REFILLS YOUR BOOST.",
    "YOUR SHOTS BOUNCE OFF WALLS.",
    "IGNORE THE FIRST HIT EACH LAP.",
    "HOMING MISSILES CAN'T LOCK ON TO YOU.",
    "BOOST METER 50% BIGGER.",
    "AMMO CRATES GIVE DOUBLE AMMO.",
    "RAMMING DAMAGES RIVALS.",
    "EVERY HIT YOU LAND REPAIRS 1 ARMOR.",
    "TAILGATING A CAR CHARGES BOOST.",
    "REPAIR 3 ARMOR EVERY LAP.",
    "+50% CRED FOR EVERY WRECK.",
    "DOUBLE DAMAGE. CURSE: YOU TAKE DOUBLE.",
    "HUGE TOP SPEED. CURSE: NO BRAKES.",
    "DOUBLE RACE CRED. CURSE: +1 HEAT/RACE.",
    "DRIVE THROUGH CARS. CURSE: -3 ARMOR.",
};
static const char * const chassis_names[NUM_CHASSIS] = { "ENGINE", "PLATING", "TIRES", "AMMO RACK" };
static const char * const chassis_desc[NUM_CHASSIS] = {
    "MORE TOP SPEED.", "+2 MAX ARMOR.", "SHARPER STEERING.", "+2 MAX AMMO."
};
static const uint8_t chassis_price[MAX_CHASSIS_LEVEL] = { 60, 90, 130 };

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

uint8_t give_mod(uint8_t id) BANKED {
    uint8_t slot = free_mod_slot();
    if (id == NO_ITEM || has_mod(id)) return 0;
    if (slot == NO_ITEM) return 0;
    run.mods[slot] = id;
    return 1;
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
    print(1, 1, "HEAT");
    for (i = 0; i < MAX_HEAT; i++) put_tile(5 + i, 1, i < run.heat ? UI_HEAT : UI_PIP_EMPTY);
    attr_rect(5, 1, 5, 1, 5);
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
            put_tile(14, y + i, UI_CRED);
            print_num(15, y + i, o->price, 4);
        }
    }
    fill_area(1, y + num_offers, 19, 1, 0);
    print(2, y + num_offers, "LEAVE");
}

static void show_desc(uint8_t sel) {
    fill_area(0, 13, 20, 3, 0);
    attr_rect(0, 13, 20, 3, 6);
    if (sel < num_offers && offers[sel].kind != K_SOLD) print_wrap(1, 13, 18, 3, offer_desc(&offers[sel]));
}

static void message(const char *s) {
    fill_area(0, 13, 20, 3, 0);
    attr_rect(0, 13, 20, 3, 3);
    print_wrap(1, 13, 18, 3, s);
}

/* Asks which mod to replace. Returns the slot, or NO_ITEM to cancel. */
static uint8_t pick_mod_slot(void) {
    uint8_t i, sel;
    fill_area(0, 12, 20, 5, 0);
    attr_rect(0, 12, 20, 5, PAL_UI);
    print(1, 12, "REPLACE WHICH MOD?");
    attr_rect(1, 12, 18, 1, 3);
    for (i = 0; i < MAX_MODS; i++) {
        mod_name(run.mods[i], strbuf);
        print(2, 13 + i, strbuf);
    }
    print(2, 16, "CANCEL");
    sel = menu_select(1, 13, 4, 0);
    fill_area(0, 12, 20, 5, 0);
    attr_rect(0, 12, 20, 5, PAL_UI);
    if (sel == 0xFF || sel == 3) return NO_ITEM;
    return sel;
}

static uint8_t pick_weapon_slot(void) {
    uint8_t sel;
    if (run.driver != DRV_HEX) return 0;
    fill_area(0, 12, 20, 5, 0);
    print(1, 12, "WHICH SLOT?");
    attr_rect(1, 12, 18, 1, 3);
    weapon_name(run.weapon[0], strbuf);
    print(2, 13, strbuf);
    weapon_name(run.weapon[1], strbuf);
    print(2, 14, strbuf);
    print(2, 15, "CANCEL");
    sel = menu_select(1, 13, 3, 0);
    fill_area(0, 12, 20, 5, 0);
    attr_rect(0, 12, 20, 5, PAL_UI);
    if (sel == 0xFF || sel == 2) return NO_ITEM;
    return sel;
}

/* Applies a purchase. Returns 1 if it went through. */
static uint8_t buy(Offer *o) {
    uint8_t slot;
    if (!offer_available(o) || o->kind == K_SOLD) { sfx(SFX_DENY); return 0; }
    if (run.cred < o->price) { sfx(SFX_DENY); message("NOT ENOUGH CRED."); return 0; }
    switch (o->kind) {
    case K_CHASSIS:
        run.chassis[o->id]++;
        break;
    case K_MOD:
        slot = free_mod_slot();
        if (slot == NO_ITEM) slot = pick_mod_slot();
        if (slot == NO_ITEM) return 0;
        run.mods[slot] = o->id;
        o->kind = K_SOLD;
        break;
    case K_WEAPON:
        slot = pick_weapon_slot();
        if (slot == NO_ITEM) return 0;
        run.weapon[slot] = o->id;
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
    draw_offers(y);
    show_desc(0);
    for (;;) {
        if (sel != old) {
            if (old != 0xFF) { put_tile(1, y + old, 0); attr_rect(2, y + old, 18, 1, PAL_UI); }
            put_tile(1, y + sel, UI_CURSOR);
            attr_rect(2, y + sel, 18, 1, 2);
            show_desc(sel);
            old = sel;
        }
        frame();
        if (joy_pressed & J_UP) { sel = sel ? sel - 1 : num_offers; sfx(SFX_MOVE); }
        if (joy_pressed & J_DOWN) { sel = sel < num_offers ? sel + 1 : 0; sfx(SFX_MOVE); }
        if (joy_pressed & J_B) { sfx(SFX_DENY); return; }
        if (joy_pressed & (J_A | J_START)) {
            if (sel == num_offers) { sfx(SFX_OK); return; }
            if (buy(&offers[sel])) {
                if (black_market) {
                    if (!(run.faction[FAC_NET] >= 3 && (rng() & 1)) && run.heat < MAX_HEAT) {
                        run.heat++;
                        message("DEAL DONE. HEAT +1. DON'T GET CAUGHT.");
                    } else {
                        message("GHOSTWIRE SCRUBBED THE RECORDS. NO HEAT.");
                    }
                    draw_heat();
                } else {
                    reprice_chassis();
                }
                draw_cred();
                draw_offers(y);
                old = 0xFF;
                if (black_market) { wait_frames(50); }
            } else {
                old = 0xFF;
            }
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
    print(1, 2, "UPGRADE");
    print(14, 2, "PRICE");
    attr_rect(1, 2, 19, 1, 6);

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
        offers[num_offers].price = discount(100 + rng_range(6) * 10, FAC_CORP, 20);
        num_offers++;
    }
    do { w = rng_range(W_RAIL); } while (owned_weapon(w));
    offers[num_offers].kind = K_WEAPON;
    offers[num_offers].id = w;
    offers[num_offers].price = discount(80 + rng_range(5) * 10, FAC_CORP, 20);
    num_offers++;
    if (run.strikes) {
        offers[num_offers].kind = K_INSURANCE;
        offers[num_offers].id = 0;
        offers[num_offers].price = discount(150, FAC_CORP, 20);
        num_offers++;
    }
    print(0, 17, "A:BUY  B:LEAVE");
    attr_rect(0, 17, 20, 1, 6);
    music_play(SONG_SHOP);
    screen_on();
    shop_loop(3, 0);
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
            offers[num_offers].price = 120;
        } else if (k < 7) { /* rail gun */
            if (owned_weapon(W_RAIL)) continue;
            offers[num_offers].kind = K_WEAPON;
            offers[num_offers].id = W_RAIL;
            offers[num_offers].price = 140;
        } else { /* cheap common mod */
            id = random_common_mod();
            if (id == NO_ITEM) continue;
            offers[num_offers].kind = K_MOD;
            offers[num_offers].id = id;
            offers[num_offers].price = 70;
        }
        dup = 0;
        for (j = 0; j < num_offers; j++)
            if (offers[j].kind == offers[num_offers].kind && offers[j].id == offers[num_offers].id) dup = 1;
        if (dup) continue;
        offers[num_offers].price = discount(offers[num_offers].price, FAC_GANG, 25);
        num_offers++;
    }
    print(0, 17, "A:BUY  B:LEAVE");
    attr_rect(0, 17, 20, 1, 6);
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
    can_fine = run.cred >= 150;
    can_mod = run.mods[0] != NO_ITEM || run.mods[1] != NO_ITEM || run.mods[2] != NO_ITEM;
    sato = run.faction[FAC_CORP] >= 3;
    print(2, 12, "PAY 150 FINE");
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
            run.cred -= 150;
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
    print(14, 17, "A:OK");
    while (!(wait_button() & (J_A | J_START)));
    sfx(SFX_OK);
}
