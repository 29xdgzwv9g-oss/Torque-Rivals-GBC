/* Vance and Sable. Only this bank dereferences the generated dialogue. */
#pragma bank 255

#include "story.h"
#include "gfx.h"
#include "music.h"
#include "race.h"
#include "screens.h"

typedef struct {
    uint8_t who;
    const char *line;
} Page;

typedef struct {
    const char *label, *effect, *effect2, *reply;
    int8_t hearts;
    int16_t cred;
    uint8_t mod, tune, bet, prize;
} Choice;

enum { WHEN_ANY, WHEN_WARM, WHEN_COLD, WHEN_LOCKED, WHEN_UNLOCKED };

typedef struct {
    uint8_t after, when, who, count;
    const char *line;
    Choice choices[3];
} Scene;

typedef struct {
    const char *title, *line;
} Ending;

#include "story_data.h"

static const char * const face_names[] = {        /* only the faces that talk */
    "VANCE", "SABLE", "HEX", "STATIC", "ZERO"
};

void draw_hearts(uint8_t x, uint8_t y) BANKED {
    uint8_t i;
    for (i = 0; i < MAX_HEARTS; i++) {
        put_tile(x + i, y, i < run.hearts ? UI_HEART : UI_HEART_EMPTY);
        attr_rect(x + i, y, 1, 1, i < run.hearts ? 5 : 6);
    }
}

static void frame_face(uint8_t face, const char *title) {
    screen_off();
    cls();
    gfx_menu_palettes();
    gfx_portrait(face, 1, 1);
    print(8, 1, title);
    attr_rect(8, 1, 12, 1, 2);
    if (face == P_SABLE || face == P_SABLE_WARM) draw_hearts(8, 3);
    fill_area(0, 7, 20, 1, UI_NEON);
    attr_rect(0, 7, 20, 1, 3);
}

/* Prints a line in the lower half, over as many pages as it needs. */
static void say(const char *line) {
    do {
        fill_area(0, 8, 20, 10, 0);
        attr_rect(0, 8, 20, 10, PAL_UI);
        line = print_wrap(1, 9, 18, 7, line);
        print(14, 17, line ? "A:MORE" : "A:NEXT");
        attr_rect(14, 17, 6, 1, 2);
        screen_on();
        while (!(wait_button() & (J_A | J_START)));
        sfx(SFX_MOVE);
    } while (line);
}

static void scene(uint8_t face, const char *title, const char *line, uint8_t song) {
    music_play(song);
    frame_face(face, title);
    say(line);
}

/* Sable has her own theme; everyone else shares one. */
static uint8_t song_for(uint8_t face) {
    return face == P_SABLE ? SONG_SABLE : SONG_RIVAL;
}

void story_intro(void) BANKED {
    uint8_t i;
    for (i = 0; i < sizeof(intro) / sizeof(Page); i++)
        scene(intro[i].who, face_names[intro[i].who], intro[i].line, song_for(intro[i].who));
}

void story_defeat(void) BANKED {
    scene(P_STATIC, "STATIC", DEFEAT, SONG_RIVAL);
}

void race_tip(uint8_t y) BANKED {
    print_wrap(1, y, 18, 4, tips[run.race]);
}

static const Scene *find_scene(void) {
    uint8_t i, volt = (save.unlocked >> RIDE_VOLT) & 1;
    const Scene *s = scenes;
    for (i = 0; i < sizeof(scenes) / sizeof(Scene); i++, s++) {
        if (s->after != run.race + 1) continue;
        if (s->when == WHEN_ANY ||
            (s->when == WHEN_WARM && run.hearts >= HEARTS_ALLY) ||
            (s->when == WHEN_COLD && run.hearts < HEARTS_ALLY) ||
            (s->when == WHEN_LOCKED && !volt) || (s->when == WHEN_UNLOCKED && volt)) return s;
    }
    return 0;
}

static uint8_t can_choose(const Choice *c) {
    if (c->cred < 0 && run.cred < (uint16_t)-c->cred) return 0;
    if (c->mod && run.mods[0] == NO_ITEM && run.mods[1] == NO_ITEM && run.mods[2] == NO_ITEM) return 0;
    return 1;
}

static void apply(const Choice *c) {
    uint8_t i;
    if (c->hearts) {
        change_hearts(c->hearts);
        sfx(c->hearts > 0 ? SFX_HEART : SFX_DENY);
    } else sfx(SFX_OK);
    change_cred(c->cred);
    if (c->mod)
        for (i = MAX_MODS; i--;)
            if (run.mods[i] != NO_ITEM) { run.mods[i] = NO_ITEM; break; }
    if (c->tune != NO_ITEM) {
        if (run.tune[c->tune] < MAX_TUNE_LEVEL) run.tune[c->tune]++;
        else change_cred(PRICE_TUNE);   /* already maxed: paid out instead */
    }
    if (c->bet) run.bet = c->bet;
    if (c->prize) run.prize = c->prize;
}

/* Every choice shows its full effect, on screen at the same time. */
void story_event(void) BANKED {
    const Scene *s = find_scene();
    const Choice *c;
    uint8_t sel = 0, i, y, rows[3], wary = run.hearts < HEARTS_ALLY;
    if (!s) return;
    scene(s->who, face_names[s->who], s->line, song_for(s->who));
    fill_area(0, 8, 20, 10, 0);
    print(8, 5, "CRED");
    print_num(13, 5, run.cred, 4);
    attr_rect(13, 5, 4, 1, 4);
    y = 8;
    for (i = 0; i < s->count; i++) {
        c = &s->choices[i];
        rows[i] = y;
        print(2, y++, c->label);
        print(2, y, c->effect);
        attr_rect(2, y++, 18, 1, can_choose(c) ? 4 : 6);
        if (*c->effect2) {
            print(2, y, c->effect2);
            attr_rect(2, y++, 18, 1, 4);
        }
        y++;
    }
    print(2, 17, "A:CHOOSE");
    attr_rect(2, 17, 10, 1, 3);
    for (;;) {
        for (i = 0; i < s->count; i++) {
            y = rows[i];
            put_tile(0, y, i == sel ? UI_CURSOR : 0);
            attr_rect(0, y, 20, 1, i == sel ? 2 : can_choose(&s->choices[i]) ? PAL_UI : 6);
        }
        do { frame(); } while (!(joy_pressed & (J_UP | J_DOWN | J_A | J_START)));
        if (joy_pressed & (J_A | J_START)) {
            if (can_choose(&s->choices[sel])) break;
            sfx(SFX_DENY);
            continue;
        }
        if (joy_pressed & J_UP) sel = sel ? sel - 1 : s->count - 1;
        else sel = sel + 1 < s->count ? sel + 1 : 0;
        sfx(SFX_MOVE);
    }
    c = &s->choices[sel];
    apply(c);
    if (s->who == P_SABLE) {
        draw_hearts(8, 3);
        if (c->hearts > 0) gfx_portrait(P_SABLE_WARM, 1, 1);
    }
    print(8, 5, "         ");
    say(c->reply);
    if (wary && run.hearts >= HEARTS_ALLY) say("SABLE LIKES YOU. SHE WON'T SHOOT AT YOU ANYMORE.");
    /* The last talk before Zero Point: did she come, and did you sell her out? */
    if (c->prize)
        scene(P_SABLE, "SABLE", run.hearts < HEARTS_ALLY ? FINAL_ENEMY :
              c->prize == PRIZE_THRONE ? FINAL_GREEDY : FINAL_ALLY, SONG_SABLE);
}

void duel_line(uint8_t id, char *out) BANKED {
    str_copy(out, duels[id]);
}

void wreck_banter(uint8_t id, char *out) BANKED {
    str_copy(out, id == RIVAL_SABLE ? BANTER_SABLE : BANTER_ZERO);
}

void ending_name(uint8_t id, char *out) BANKED {
    str_copy(out, endings[id].title);
}

void story_ending(void) BANKED {
    uint8_t id = END_ASH, song;
    if (run.prize == PRIZE_THRONE) id = END_THRONE;
    else if (run.hearts >= HEARTS_LOVE) id = END_GOLDEN;
    else if (run.hearts >= HEARTS_ALLY) id = END_TAILLIGHTS;
    save.endings |= 1 << id;
    song = id == END_GOLDEN || id == END_TAILLIGHTS ? SONG_SABLE_WARM : SONG_ENDING;
    music_play(song);
    if (id == END_GOLDEN) {
        /* The only scene with both of them in frame. */
        screen_off();
        cls();
        gfx_menu_palettes();
        gfx_portrait(P_VANCE, 2, 1);
        gfx_portrait_two(P_SABLE_WARM, 12, 1);
        put_tile(9, 2, UI_HEART);
        put_tile(10, 4, UI_HEART);
        put_tile(9, 6, UI_HEART);
        attr_rect(9, 1, 2, 6, 5);
        fill_area(0, 7, 20, 1, UI_NEON);
        attr_rect(0, 7, 20, 1, 2);
        say(endings[id].line);
    } else {
        scene(id == END_TAILLIGHTS ? P_SABLE_WARM : id == END_ASH ? P_VANCE : P_ZERO,
              endings[id].title, endings[id].line, song);
    }
    screen_off();
    cls();
    gfx_menu_palettes();
    print(3, 3, "NEO-KAIDO LEAGUE");
    print(5, 4, "CHAMPION");
    attr_rect(0, 3, 20, 2, 3);
    print(3, 7, "ENDING:");
    print(3, 8, endings[id].title);
    attr_rect(3, 8, 14, 1, 2);
    draw_hearts(3, 10);
    print(3, 12, "TOTAL CRED");
    print_num(14, 12, run.score, 4);
    attr_rect(14, 12, 5, 1, 4);
    print(3, 13, "RETRIES");
    print_num(16, 13, run.retries, 2);
    if (!save.runs_won) {
        print(3, 15, "NEW GAME + OPEN!");
        attr_rect(3, 15, 16, 1, 5);
    }
    print(14, 17, "A:NEXT");
    screen_on();
    while (!(wait_button() & (J_A | J_START)));
    if (!(save.endings & (1 << END_GOLDEN))) scene(P_STATIC, "STATIC", HINT, SONG_ENDING);
}
