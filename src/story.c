/* Only this bank dereferences the generated dialogue pointers. */
#pragma bank 255

#include "story.h"
#include "gfx.h"
#include "music.h"
#include "screens.h"

typedef struct {
    const char *label, *preview;
    uint8_t bond;
    int8_t heat;
    uint8_t cred, quest;
} Choice;

typedef struct {
    const char *line;
    Choice choices[2];
} Encounter;

#include "story_data.h"

static void scene(uint8_t face, const char *title, const char *line, uint8_t song) {
    screen_off();
    cls();
    gfx_menu_palettes();
    gfx_portrait(face, 1, 1);
    print(8, 2, title);
    attr_rect(8, 2, 12, 1, 2);
    if (face < NUM_LEADS && face != run.driver) {
        print(8, 4, "BOND  /3");
        print_num(13, 4, run.bond[face], 1);
    }
    fill_area(0, 7, 20, 1, UI_NEON);
    attr_rect(0, 7, 20, 1, 3);
    music_play(song);
    do {
        fill_area(0, 8, 20, 10, 0);
        line = print_wrap(0, 8, 20, 9, line);
        print(13, 17, line ? "A:MORE" : "A:NEXT");
        screen_on();
        while (!(wait_button() & (J_A | J_START)));
    } while (line);
}

void story_intro(void) BANKED {
    scene(P_STATIC, "STATIC", INTRO, SONG_STORY);
}

void story_defeat(void) BANKED {
    scene(P_STATIC, "BUSTED", DEFEAT, SONG_STORY);
}

void final_challenge(void) BANKED {
    print(0, 6, FINALE);
    attr_rect(0, 6, 20, 1, 2);
}

uint8_t event_speaker(void) BANKED {
    if (run.race + 1 == HEX_AFTER && !(save.unlocked & (1 << DRV_HEX))) return P_HEX;
    return run.driver == DRV_HEX ? (run.race & 1) : (run.driver ^ 1);
}

void story_event(void) BANKED {
    const Encounter *e;
    const Choice *choice;
    uint8_t speaker = event_speaker(), sel = 0, i, y;
    int8_t heat;
    if (speaker == P_HEX) e = &extraction;
    else if (speaker == DRV_VANCE) e = &vance_events[run.race % (sizeof(vance_events) / sizeof(Encounter))];
    else e = &sable_events[run.race % (sizeof(sable_events) / sizeof(Encounter))];
    driver_name(speaker, strbuf);
    scene(speaker, strbuf, e->line, SONG_STORY);
    fill_area(0, 8, 20, 10, 0);
    print(0, 8, "HEAT");
    print_num(5, 8, run.heat, 1);
    print(9, 8, "CRED");
    print_num(14, 8, run.cred, 4);
    for (i = 0; i < 2; i++) {
        y = 10 + i * 3;
        print(2, y, e->choices[i].label);
        print(0, y + 1, e->choices[i].preview);
        attr_rect(0, y + 1, 20, 1, 4);
    }
    print(0, 17, "UP/DOWN   A:COMMIT");
    for (;;) {
        put_tile(0, 10, sel ? 0 : UI_CURSOR);
        put_tile(0, 13, sel ? UI_CURSOR : 0);
        attr_rect(2, 10, 18, 1, sel ? PAL_UI : 2);
        attr_rect(2, 13, 18, 1, sel ? 2 : PAL_UI);
        do { frame(); } while (!(joy_pressed & (J_UP | J_DOWN | J_A)));
        if (joy_pressed & J_A) break;
        sel ^= 1;
        sfx(SFX_MOVE);
    }
    choice = &e->choices[sel];
    if (choice->bond) gain_bond(speaker);
    heat = run.heat + choice->heat;
    run.heat = heat < 0 ? 0 : heat > MAX_HEAT ? MAX_HEAT : heat;
    run.cred += choice->cred;
    if (run.cred > 9999) run.cred = 9999;
    run.quest = choice->quest;
    sfx(SFX_OK);
}

/* Called only on Results. Accepting the job is never an unlock. */
void extraction_result(void) BANKED {
    if (!run.quest) return;
    run.quest = 0;
    if (race_enforcer && !race_retired && race_place <= HEX_TOP) {
        save.unlocked |= 1 << DRV_HEX;
        print(0, 6, HEX_SUCCESS);
        attr_rect(0, 6, 20, 1, 2);
    } else {
        print(0, 6, HEX_FAILURE);
        attr_rect(0, 6, 20, 1, 5);
    }
}

void wreck_banter(uint8_t id, char *out) BANKED {
    str_copy(out, id == DRV_VANCE ? BANTER_VANCE : id == DRV_SABLE ? BANTER_SABLE : BANTER_ZERO);
}

void story_ending(void) BANKED {
    uint8_t ending, lead = NO_ITEM;
    music_play(SONG_ENDING);
    if (PARTNER(DRV_VANCE) && PARTNER(DRV_SABLE)) {
        screen_off();
        cls();
        gfx_menu_palettes();
        print(1, 3, "WHO RIDES WITH YOU?");
        print(3, 6, "VANCE / ROMANCE");
        print(3, 7, "SABLE / CREW");
        screen_on();
        do { lead = menu_select(2, 6, 2, 0); } while (lead == NO_ITEM);
    } else if (PARTNER(DRV_VANCE)) lead = DRV_VANCE;
    else if (PARTNER(DRV_SABLE)) lead = DRV_SABLE;

    if (lead == DRV_VANCE) {
        ending = END_VANCE;
        scene(P_VANCE, "CROSSFIRE", ENDINGS_VANCE, SONG_ENDING);
    } else if (lead == DRV_SABLE && run.driver == DRV_HEX) {
        ending = END_CREW;
        scene(P_SABLE, "RIDE OR DIE", ENDINGS_CREW, SONG_ENDING);
    } else if (lead == DRV_SABLE) {
        ending = END_SABLE;
        scene(P_SABLE, "NIGHTFALL", ENDINGS_SABLE, SONG_ENDING);
    } else if (run.heat >= 4) {
        ending = END_WANTED;
        scene(P_STATIC, "MOST WANTED", ENDINGS_WANTED, SONG_ENDING);
    } else {
        ending = END_ASH;
        scene(P_ZERO, "CROWN OF ASH", ENDINGS_ASH, SONG_ENDING);
    }
    if (lead != NO_ITEM && run.heat >= 4) scene(lead, "OUTLAW DUO", ENDINGS_OUTLAW, SONG_ENDING);
    save.endings |= 1 << ending;
}
