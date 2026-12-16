/* Story scenes: run intro, one event before each race, the finale and the endings. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "screens.h"
#include "shop.h"
#include "save.h"
#include "story.h"

enum { SP_NONE, SP_MOD, SP_CURSE, SP_HEX, SP_BET, SP_STRIKE, SP_GAMBLE };

typedef struct {
    int8_t cred;              /* in tens */
    int8_t heat;
    int8_t fac[NUM_FACTIONS];
    uint8_t special;
    const char *reply;
} Effect;

typedef struct {
    uint8_t portrait;
    uint8_t faction;          /* speaker's faction, or NO_ITEM */
    const char *speaker;
    const char *text;
    uint8_t count;
    const char *choice[3];
    Effect eff[3];
} Event;

#define NUM_EVENTS   11
#define EV_ECHO_REQ  6
#define SEEN_FINALE  0x8000

static const char * const fac_long[NUM_FACTIONS] = { "JACKALS", "KUROGANE", "GHOSTWIRE" };
static const char * const fac_short[NUM_FACTIONS] = { "JACK", "KURO", "GHOST" };

/* district d draws from events pool_start[d] .. pool_start[d] + pool_size[d] - 1 */
static const uint8_t pool_start[4] = { 0, 3, 6, 9 };
static const uint8_t pool_size[4] = { 3, 3, 3, 2 };

static const Event events[NUM_EVENTS] = {
    /* ---- Neon Docks */
    { P_MAMA, FAC_GANG, "MAMA KURO",
      "KID. MY CREW LOST A CRATE OF CHROME ON PIER 9 AND KUROGANE IS SNIFFING AROUND. HAUL IT OUT BEFORE YOUR RACE?",
      3, { "HAUL THE CRATE", "TIP OFF KUROGANE", "NOT MY PROBLEM" },
      { { 6, 1, { 2, -1, 0 }, SP_NONE, "MAMA GRINS. \"YOU'LL GO FAR, KID. OR STRAIGHT TO JAIL.\"" },
        { 4, 0, { -2, 2, 0 }, SP_NONE, "A KUROGANE DRONE SWOOPS ON THE PIER. MAMA WILL REMEMBER THIS." },
        { 0, 0, { 0, 0, 0 }, SP_NONE, "YOU KEEP YOUR HANDS CLEAN. FOR NOW." } } },
    { P_ECHO, FAC_NET, "ECHO",
      "PSST. GHOSTWIRE CAN PATCH YOUR CAR'S FIRMWARE. FREE. WE JUST WANT TO RIDE ALONG IN YOUR TELEMETRY.",
      3, { "LET THEM IN", "REPORT THE HACK", "NO THANKS" },
      { { 0, 0, { 0, -1, 2 }, SP_MOD, "YOUR DASH FLICKERS GREEN. SOMETHING NEW IS RUNNING UNDER THE HOOD." },
        { 5, 0, { 0, 1, -2 }, SP_NONE, "KUROGANE PAYS A SMALL BOUNTY FOR THE TIP. ECHO GOES DARK." },
        { 0, 0, { 0, 0, 0 }, SP_NONE, "ECHO SHRUGS AND FADES INTO THE NEON." } } },
    { P_SATO, FAC_CORP, "SATO",
      "KUROGANE SPONSORS CLEAN RACERS. SIGN WITH US AND YOUR RECORD STAYS... SPOTLESS.",
      3, { "SIGN THE DEAL", "ASK FOR CASH", "WALK AWAY" },
      { { 0, -2, { -1, 2, 0 }, SP_NONE, "\"A WISE CHOICE.\" YOUR HEAT FILE QUIETLY SHRINKS." },
        { 8, 0, { 0, 1, -1 }, SP_NONE, "SATO SLIDES A CRED CHIP ACROSS THE TABLE. \"WE WILL TALK AGAIN.\"" },
        { 0, 0, { 1, -1, 0 }, SP_NONE, "WORD GETS AROUND THAT YOU TOLD THE SUITS NO. THE STREETS RESPECT THAT." } } },

    /* ---- Kabuki Row */
    { P_STATIC, NO_ITEM, "STATIC",
      "UNDERGROUND BOOK IS OPEN TONIGHT. PUT 50 CRED ON YOURSELF AND MAYBE WALK AWAY WITH 150.",
      2, { "BET 50 CRED", "PASS" },
      { { -5, 0, { 0, 0, 0 }, SP_GAMBLE, "STATIC TAKES YOUR CHIP AND ROLLS THE NEON DICE..." },
        { 0, 0, { 0, 0, 0 }, SP_NONE, "\"SUIT YOURSELF. THE HOUSE ALWAYS WINS ANYWAY.\"" },
        { 0 } } },
    { P_MAMA, FAC_GANG, "MAMA KURO",
      "KUROGANE GOONS ARE SHAKING DOWN THE NOODLE STANDS ON KABUKI ROW. FANCY THROWING A FEW SPARKS AT THEM?",
      3, { "STIR UP TROUBLE", "PAY THEM OFF (40)", "STAY OUT OF IT" },
      { { 3, 1, { 2, -2, 0 }, SP_NONE, "THE STREET CHEERS AS THE GOONS SCATTER. THE NOODLES ARE ON THE HOUSE." },
        { -4, 0, { 1, 1, 0 }, SP_NONE, "IT COSTS YOU, BUT NOBODY GETS HURT. BOTH SIDES NOTICE." },
        { 0, 0, { -1, 0, 0 }, SP_NONE, "MAMA SPITS. \"I THOUGHT YOU HAD A SPINE.\"" } } },
    { P_ZERO, NO_ITEM, "ZERO",
      "SO YOU'RE THE NEW BLOOD. I'LL SEE YOU AT ZERO POINT... IF YOU LAST THAT LONG.",
      2, { "BET ME 200 CRED", "JUST WATCH ME" },
      { { 0, 0, { 0, 0, 0 }, SP_BET, "ZERO LAUGHS. \"DEAL. BEAT ME IN THE FINAL AND IT'S YOURS.\"" },
        { 0, 0, { 0, 0, 0 }, SP_NONE, "ZERO SMIRKS AND BURNS RUBBER INTO THE RAIN." },
        { 0 } } },

    /* ---- Skyline Arcology */
    { P_ECHO, FAC_NET, "ECHO",
      "ONE OF OURS, HEX, IS LOCKED IN A KUROGANE LAB UP HERE. GET HER OUT IN YOUR TRUNK. THEY WILL HUNT YOU FOR IT.",
      3, { "SMUGGLE HEX OUT", "TOO RISKY", "SELL THE INTEL" },
      { { 0, 2, { 0, -3, 3 }, SP_HEX, "HEX CURLS UP IN THE TRUNK. \"I OWE YOU ONE.\"  HEX IS NOW A PLAYABLE DRIVER!" },
        { 0, 0, { 0, 0, -1 }, SP_NONE, "ECHO GOES SILENT. THE LINE CLICKS DEAD." },
        { 10, 0, { 0, 2, -3 }, SP_NONE, "SATO'S PEOPLE PAY WELL. GHOSTWIRE WILL NOT FORGET." } } },
    { P_SATO, FAC_CORP, "SATO",
      "OUR LAB NEEDS A TEST DRIVER FOR A PROTOTYPE PART. IT IS... MOSTLY STABLE.",
      2, { "INSTALL IT", "DECLINE" },
      { { 0, 0, { 0, 1, 0 }, SP_CURSE, "THE PART HUMS UNDER YOUR SEAT. POWERFUL. A LITTLE TOO HOT." },
        { 0, 0, { 0, 0, 0 }, SP_NONE, "\"PITY. THE LAST DRIVER SAID NO TOO.\"" },
        { 0 } } },
    { P_STATIC, NO_ITEM, "STATIC",
      "A KUROGANE ARMORED TRUCK IS PARKED ON THE SKYWAY, UNGUARDED. ITS PARTS WOULD FETCH A FORTUNE.",
      2, { "STRIP IT", "LEAVE IT" },
      { { 10, 2, { 1, -1, 0 }, SP_NONE, "YOU WORK FAST. SIRENS WAIL AS YOU PEEL AWAY WITH A TRUNK FULL OF CHROME." },
        { 0, 0, { 0, 0, 0 }, SP_NONE, "\"BORING. BUT YOU'LL PROBABLY LIVE LONGER.\"" },
        { 0 } } },

    /* ---- The Undersink */
    { P_MAMA, FAC_GANG, "MAMA KURO",
      "THE UNDERSINK IS FLOODING AGAIN. OUR PEOPLE NEED PUMPS, AND YOUR CRED COULD BUY THEM.",
      2, { "DONATE 80 CRED", "KEEP IT" },
      { { -8, -1, { 2, 0, 1 }, SP_NONE, "MAMA NODS. \"THE SINK REMEMBERS ITS FRIENDS.\" EVEN THE COPS LOOK AWAY." },
        { 0, 0, { -1, 0, 0 }, SP_NONE, "THE WATER KEEPS RISING. NOBODY WAVES AS YOU DRIVE PAST." },
        { 0 } } },
    { P_ECHO, FAC_NET, "ECHO",
      "I CAN GET INTO THE LEAGUE SERVERS FROM DOWN HERE. FOR A PRICE I'LL ERASE A STRIKE. OR BUY A PART OFF MY FRIEND.",
      3, { "ERASE STRIKE (60)", "BUY A MOD (90)", "MOVE ON" },
      { { -6, 0, { 0, -1, 1 }, SP_STRIKE, "A FEW KEYSTROKES LATER, YOUR RECORD LOOKS A LOT CLEANER." },
        { -9, 0, { 0, 0, 1 }, SP_MOD, "A HOODED FIGURE BOLTS SOMETHING SHINY UNDER YOUR CAR." },
        { 0, 0, { 0, 0, 0 }, SP_NONE, "\"YOUR LOSS. STAY DRY.\"" } } },
};

static const Event finale = {
    P_ZERO, NO_ITEM, "ZERO",
    "ZERO POINT. THE WHOLE CITY IS WATCHING, AND EVERY FACTION WANTS YOU TO WIN FOR THEM. WHO DO YOU RACE FOR?",
    3, { "THE JACKALS", "KUROGANE", "GHOSTWIRE" },
    { { 0, 0, { 2, 0, 0 }, SP_NONE, "YOU PAINT THE JACKAL SIGIL ON YOUR HOOD. THE DOCKS ROAR." },
      { 0, 0, { 0, 2, 0 }, SP_NONE, "KUROGANE'S LOGO LIGHTS UP EVERY SCREEN IN THE CITY." },
      { 0, 0, { 0, 0, 2 }, SP_NONE, "GHOSTWIRE HIJACKS THE BROADCAST TO CHEER YOU ON." } }
};

/* ---------------------------------------------------------------- scene drawing */
static void scene_begin(uint8_t portrait, const char *speaker, uint8_t fac) {
    screen_off();
    cls();
    hide_all_sprites();
    gfx_menu_palettes();
    fill_area(0, 0, 20, 1, UI_NEON);
    attr_rect(0, 0, 20, 1, 3);
    gfx_portrait(portrait, 1, 1);
    print(8, 2, speaker);
    attr_rect(8, 2, 12, 1, 2);
    if (fac != NO_ITEM) {
        print(8, 3, fac_long[fac]);
        attr_rect(8, 3, 12, 1, 3);
        print(8, 5, "STANDING");
        if (run.faction[fac] < 0) {
            put_tile(17, 5, '-' - 32);
            print_num(18, 5, -run.faction[fac], 1);
        } else {
            put_tile(17, 5, '+' - 32);
            print_num(18, 5, run.faction[fac], 1);
        }
    }
    draw_box(0, 7, 20, 7);
}

static void wait_a(void) {
    print(17, 17, "A>");
    attr_rect(17, 17, 2, 1, 2);
    while (!(wait_button() & (J_A | J_START)));
    sfx(SFX_OK);
    print(17, 17, "  ");
}

/* Shows text in the box, a page at a time. The last page stays on screen. */
static void show_text(const char *s) {
    for (;;) {
        fill_area(1, 8, 18, 5, 0);
        s = print_wrap(1, 8, 18, 5, s);
        if (!s) return;
        wait_a();
    }
}

static void clear_lower(void) {
    fill_area(0, 14, 20, 4, 0);
    attr_rect(0, 14, 20, 4, PAL_UI);
}

static uint8_t sum_x, sum_y;

static void sum_item(const char *label, int16_t v, uint8_t pal) {
    print(sum_x, sum_y, label);
    put_tile(sum_x + strlen(label) + 1, sum_y, (v < 0 ? '-' : '+') - 32);
    print_num(sum_x + strlen(label) + 2, sum_y, v < 0 ? -v : v, 1);
    attr_rect(sum_x, sum_y, 9, 1, pal);
    if (sum_x == 1) sum_x = 10;
    else { sum_x = 1; sum_y++; }
}

static void sum_text(const char *s, uint8_t pal) {
    if (sum_x != 1) { sum_x = 1; sum_y++; }
    print(1, sum_y, s);
    attr_rect(1, sum_y, 18, 1, pal);
    sum_y++;
}

static int8_t clamp_fac(int8_t v) {
    if (v > 5) return 5;
    if (v < -5) return -5;
    return v;
}

static void apply_effect(const Effect *e) {
    uint8_t i, m, gift = NO_ITEM;
    int16_t c = (int16_t)e->cred * 10;
    if (e->special == SP_MOD || e->special == SP_CURSE) {
        gift = e->special == SP_MOD ? random_common_mod() : MOD_GLASS + rng_range(4);
        if (!give_mod(gift)) gift = NO_ITEM;
        attr_rect(0, 7, 20, 7, PAL_UI);
        draw_box(0, 7, 20, 7);
    }
    clear_lower();
    show_text(e->reply);
    sum_x = 1;
    sum_y = 14;
    if (e->special == SP_GAMBLE) {
        if (rng() & 1) { c += 150; sum_text("YOU WIN THE BET!", 4); sfx(SFX_BUY); }
        else sum_text("SNAKE EYES. YOU LOSE.", 5);
    }
    if (c) {
        if (c < 0 && (uint16_t)(-c) > run.cred) run.cred = 0;
        else run.cred += c;
        sum_item("CRED", c, c > 0 ? 4 : 5);
    }
    if (e->heat) {
        m = run.heat;
        if (e->heat < 0) run.heat = (uint8_t)(-e->heat) > m ? 0 : m + e->heat;
        else run.heat = m + e->heat > MAX_HEAT ? MAX_HEAT : m + e->heat;
        sum_item("HEAT", e->heat, e->heat > 0 ? 5 : 4);
    }
    for (i = 0; i < NUM_FACTIONS; i++) {
        if (!e->fac[i]) continue;
        run.faction[i] = clamp_fac(run.faction[i] + e->fac[i]);
        sum_item(fac_short[i], e->fac[i], e->fac[i] > 0 ? 4 : 5);
    }
    switch (e->special) {
    case SP_MOD:
    case SP_CURSE:
        if (gift != NO_ITEM) {
            mod_name(gift, strbuf);
            sum_text(strbuf, e->special == SP_MOD ? 6 : 5);
        } else {
            run.cred += 50;
            sum_text("SALVAGE: +50 CRED", 4);
        }
        break;
    case SP_HEX:
        save.unlocked |= 1 << DRV_HEX;
        save_write();
        sum_text("HEX UNLOCKED!", 3);
        sfx(SFX_BUY);
        break;
    case SP_BET:
        run.flags |= FLAG_BET;
        sum_text("BET: WIN THE FINAL", 3);
        break;
    case SP_STRIKE:
        if (run.strikes) { run.strikes--; sum_text("STRIKE ERASED", 4); }
        else sum_text("NO STRIKES TO ERASE", PAL_UI);
        break;
    }
    if (run.cred > 9999) run.cred = 9999;
    wait_a();
}

static void play_event(const Event *ev) {
    uint8_t i, sel;
    int16_t cost;
    music_play(SONG_STORY);
    scene_begin(ev->portrait, ev->speaker, ev->faction);
    screen_on();
    show_text(ev->text);
    for (i = 0; i < ev->count; i++) print(2, 14 + i, ev->choice[i]);
    for (;;) {
        sel = menu_select(1, 14, ev->count, 0);
        if (sel == 0xFF) continue;
        cost = (int16_t)ev->eff[sel].cred * -10;
        if (cost > 0 && (uint16_t)cost > run.cred) {
            sfx(SFX_DENY);
            print(1, 17, "NOT ENOUGH CRED");
            attr_rect(1, 17, 15, 1, 5);
            continue;
        }
        break;
    }
    apply_effect(&ev->eff[sel]);
}

/* A monologue with no choices. */
static void play_scene(uint8_t portrait, const char *speaker, const char *text) {
    scene_begin(portrait, speaker, NO_ITEM);
    screen_on();
    show_text(text);
    wait_a();
}

/* ---------------------------------------------------------------- public */
void story_intro(void) BANKED {
    music_play(SONG_STORY);
    play_scene(P_STATIC, "STATIC",
        "WELCOME TO THE NEO-KAIDO STREET COMBAT LEAGUE. NINE RACES. FINISH TOP THREE OR TAKE A STRIKE. "
        "THREE STRIKES AND YOU'RE DONE. "
        "WIN AT ZERO POINT AND THE CITY IS YOURS.\n"
        "THE JACKALS, KUROGANE AND GHOSTWIRE ARE ALL WATCHING. PICK YOUR FRIENDS WELL. "
        "AND IF YOU NEED PARTS THE GARAGE WON'T SELL... YOU KNOW WHERE TO FIND ME.");
}

void story_event(void) BANKED {
    uint8_t d, i, n, pick, cand[3];
    if (run.race == FINAL_RACE) {
        if (run.events_seen & SEEN_FINALE) return;
        run.events_seen |= SEEN_FINALE;
        play_event(&finale);
        return;
    }
    d = run.race >> 1;
    if (d > 3) return;
    if (d == 2 && !(save.unlocked & (1 << DRV_HEX)) && !(run.events_seen & (1 << EV_ECHO_REQ))) {
        pick = EV_ECHO_REQ;
    } else {
        n = 0;
        for (i = 0; i < pool_size[d]; i++)
            if (!(run.events_seen & (1 << (pool_start[d] + i)))) cand[n++] = pool_start[d] + i;
        if (!n) return;
        pick = cand[rng_range(n)];
    }
    run.events_seen |= 1 << pick;
    play_event(&events[pick]);
}

void story_ending(void) BANKED {
    int8_t f = top_faction();
    music_play(SONG_STORY);
    save.endings |= 1 << f;
    switch (f) {
    case END_GANG:
        play_scene(P_MAMA, "MAMA KURO",
            "THE JACKALS TAKE BACK THE DOCKS THE NIGHT YOU WIN. MAMA KURO NAMES A STREET AFTER YOU.\n"
            "THE CITY IS LOUDER AND POORER... BUT IT IS FREE.  ENDING: STREET KING");
        break;
    case END_CORP:
        play_scene(P_SATO, "SATO",
            "KUROGANE BUYS THE LEAGUE AND MAKES YOU ITS FACE. YOUR SMILE IS ON EVERY BILLBOARD IN NEO-KAIDO.\n"
            "THE CHAINS ARE GOLD, AND THEY FIT PERFECTLY.  ENDING: CORPORATE ICON");
        break;
    default:
        play_scene(P_ECHO, "ECHO",
            "GHOSTWIRE BROADCASTS YOUR WIN, AND KUROGANE'S SECRETS, ON EVERY SCREEN. THE TOWERS GO DARK.\n"
            "IN THE SILENCE, A NEW CITY BEGINS TO BOOT UP.  ENDING: GHOST IN THE CITY");
        break;
    }
    if (!(save.unlocked & (1 << DRV_TETSU)))
        play_scene(P_TETSU, "TETSU",
            "SAW YOUR LAST RACE FROM THE SCRAPYARD. YOU'VE GOT GUTS. NEXT RUN, I'M DRIVING.  "
            "TETSU AND HARD MODE UNLOCKED! WINNERS ALSO START EVERY RUN WITH +100 CRED.");
    play_scene(P_ZERO, "ZERO",
        "...NOT BAD, ROOKIE. ENJOY THE VIEW FROM THE TOP. I'LL BE COMING FOR IT.  THANKS FOR PLAYING TORQUE RIVALS!");
}

void story_defeat(void) BANKED {
    music_play(SONG_STORY);
    play_scene(P_STATIC, "STATIC",
        "THREE STRIKES. THE LEAGUE PULLS YOUR LICENSE AND THE CITY FORGETS YOUR NAME BY MORNING.\n"
        "BUT THERE'S ALWAYS ANOTHER NIGHT, AND ANOTHER CAR. COME BACK WHEN YOU'RE READY.");
}
