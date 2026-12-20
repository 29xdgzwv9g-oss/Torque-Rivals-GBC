/* A fork pairs each contract with its guaranteed stop. The three paths
   converge at the next tier; no rerolls when checking the car or resuming. */
#pragma bank 255

#include "screens.h"
#include "gfx.h"
#include "music.h"
#include "story.h"
#include "track.h"

void mutator_label(uint8_t id, uint8_t y) BANKED {
    static const char * const labels[] = {
        "", "BOUNTY: 2X WRECK PAY", "REDLINE: 4X RECHARGE", "RAIN: SLIPPERY ROAD"
    };
    print(0, y, labels[id]);
    attr_rect(0, y, 20, 1, 5);
}

void route_screen(void) BANKED {
    static const char * const stops[] = { "EVENT", "MARKET", "PIT" };
    uint8_t pool[ZERO_POINT], count = 0, i, pick, y, sel = 0;
    uint8_t elite, lead, mutation, speaker;

    run.mutator = MUT_NONE;
    run.featured = NO_ITEM;
    run.stop = STOP_NONE;
    if (run.race == FINAL_RACE) {
        run.track = ZERO_POINT;
        return;
    }
    for (i = 0; i < ZERO_POINT; i++)
        if (!(run.visited & (1 << i))) pool[count++] = i;
    for (i = 0; i < 3; i++) {
        uint8_t temp = pool[i];
        pick = i + rng_range(count - i);
        pool[i] = pool[pick];
        pool[pick] = temp;
    }
    elite = rng_range(3);
    mutation = 1 + rng_range(3);
    lead = run.driver == DRV_HEX ? 1 - (run.race & 1) : run.driver ^ 1;
    speaker = event_speaker();

    for (;;) {
        screen_off();
        cls();
        gfx_menu_palettes();
        music_play(SONG_SHOP);
        print(0, 0, "ROUTE   /7 > ZERO");
        print_num(7, 0, run.race + 1, 1);
        attr_rect(0, 0, 20, 1, 2);
        print(0, 1, "1--2--3--4--5--6--7");
        attr_rect(0, 1, 19, 1, 6);
        attr_rect(run.race * 3, 1, 1, 1, 2);
        fill_area(1, 3, 1, 7, UI_VEDGE);
        fill_area(18, 4, 1, 7, UI_VEDGE);
        attr_rect(1, 3, 18, 8, 6);
        for (i = 0; i < 3; i++) {
            y = 3 + 3 * i;
            track_name(pool[i], strbuf);
            print(3, y, strbuf);
            put_tile(1, y, UI_CORNER);
            print(3, y + 1, i == elite ? "ELITE >" : "RACE  >");
            print(11, y + 1, stops[i]);
            put_tile(18, y + 1, UI_CORNER);
        }
        fill_area(0, 12, 20, 1, UI_NEON);
        print(0, 17, "A:TAKE  B:CAR STATUS");
        screen_on();
        for (;;) {
            for (i = 0; i < 3; i++) {
                y = 3 + 3 * i;
                put_tile(0, y, i == sel ? UI_CURSOR : 0);
                attr_rect(0, y, 20, 1, i == sel ? 2 : PAL_UI);
                attr_rect(0, y + 1, 20, 1, i == sel ? 2 : 3);
            }
            fill_area(0, 13, 20, 4, 0);
            attr_rect(0, 13, 20, 4, PAL_UI);
            if (sel == elite) {
                driver_name(lead, strbuf);
                print(0, 13, strbuf);
                print(6, 13, run.bond[lead] < 3 ? "+1 BOND / LAW" : "MAX BOND / LAW");
                mutator_label(mutation, 14);
                print(0, 15, "+150 CRED & RARE MOD");
            } else {
                print(0, 13, "STANDARD CONTRACT");
                print(0, 14, "FREE DRAFT AT FINISH");
            }
            if (sel == STOP_EVENT) {
                driver_name(speaker, strbuf);
                print(0, 16, speaker == P_HEX ? "EXTRACTION:" : "EVENT:");
                print(12, 16, strbuf);
            } else print(0, 16, sel == STOP_MARKET ? "STATIC: +1 HEAT/BUY" : "PIT: STRIKE/HEAT/UP");
            attr_rect(0, 16, 20, 1, 4);
            do { frame(); } while (!(joy_pressed & (J_UP | J_DOWN | J_B | J_A | J_START)));
            if (joy_pressed & J_B) { hub_screen(); break; }
            if (joy_pressed & (J_A | J_START)) {
                run.track = pool[sel];
                run.visited |= 1 << run.track;
                run.stop = sel;
                if (sel == elite) {
                    run.mutator = mutation;
                    run.featured = lead;
                    gain_bond(lead);
                }
                sfx(SFX_OK);
                return;
            }
            sel = joy_pressed & J_UP ? (sel + 2) % 3 : (sel + 1) % 3;
            sfx(SFX_MOVE);
        }
    }
}
