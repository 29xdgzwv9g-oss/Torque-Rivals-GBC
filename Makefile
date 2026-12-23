# Torque Rivals - Game Boy Color build
#
#   make        -> build/torquerivals.gbc
#   make run    -> build, then open in an emulator if one is on PATH
#   make clean
#
# Set GBDK_HOME if GBDK-2020 is not installed at /opt/gbdk.

PYTHON    ?= python3
GBDK_HOME ?= /opt/gbdk/
LCC       := $(GBDK_HOME)bin/lcc
PNG2ASSET := $(GBDK_HOME)bin/png2asset

PROJECT := torquerivals
ROM     := build/$(PROJECT).gbc

# -Wm-yC        Game Boy Color only
# -Wl-yt0x1B    cartridge type: MBC5 + RAM + BATTERY (works on almost every flash cart)
# -Wm-ya1       one 8KB save RAM bank
# -autobank     let the linker place "#pragma bank 255" files into ROM banks.
#               The ROM grows in power-of-two steps (64KB, 128KB, ...) and stays
#               well under 1MB, so it fits 512KB, 1MB and 2MB carts.
LCCFLAGS := -Wm-yC -Wl-yt0x1B -Wm-ya1 -autobank -Wb-ext=.rel -Wl-j \
            -Wm-yn"TORQUERIVAL" -Wm-yk"TR" -Wm-yl0x33
CFLAGS   := -Isrc -Ibuild/gen $(EXTRA_CFLAGS)

# Tiles only, or a picture whose 8x8 squares each pick one row of the PNG's palette.
TILEFLAGS := -map -tiles_only -keep_duplicate_tiles -noflip -keep_palette_order -b 255
PICFLAGS  := -map -keep_duplicate_tiles -noflip -keep_palette_order -use_map_attributes -b 255

SRC_C     := $(wildcard src/*.c)
SONG_C    := $(wildcard src/songs/*.c)
PORTRAITS := vance sable sable_warm hex static zero razor jinx kage blitz
DISTRICTS := docks kabuki skyline undersink zero
GEN_C     := build/gen/font.c build/gen/ui.c build/gen/icons.c build/gen/sprites.c build/gen/cars.c build/gen/tracktiles.c \
             build/gen/title.c $(PORTRAITS:%=build/gen/portrait_%.c) $(DISTRICTS:%=build/gen/district_%.c) \
             $(patsubst res/backdrops/%.png,build/gen/backdrop_%.c,$(wildcard res/backdrops/*.png)) \
             $(patsubst res/endings/%.png,build/gen/ending_%.c,$(wildcard res/endings/*.png)) \
             $(patsubst res/duel/%.png,build/gen/duel_%.c,$(wildcard res/duel/*.png))
OBJS      := $(patsubst src/%.c,build/obj/%.o,$(SRC_C)) \
             $(patsubst src/songs/%.c,build/obj/songs_%.o,$(SONG_C)) \
             $(patsubst build/gen/%.c,build/obj/gen_%.o,$(GEN_C)) \
             lib/hUGEDriver.o

all: $(ROM)

# Runs again whenever a picture changes, and stops the build if one is wrong.
build/art.ok: $(wildcard res/*.png res/*/*.png) tools/check_art.py | build/gen
	$(PYTHON) tools/check_art.py
	@touch $@

$(GEN_C): build/art.ok

build/gen build/obj:
	mkdir -p $@

build/gen/balance.h: data/balance.json tools/export_data.py | build/gen
	$(PYTHON) tools/export_data.py $< $@

build/gen/story_data.h: data/story.json tools/export_data.py | build/gen
	$(PYTHON) tools/export_data.py $< $@

build/obj/story.o: build/gen/story_data.h

build/gen/title.c: res/title.png | build/gen
	$(PNG2ASSET) $< -o $@ $(PICFLAGS) -tile_origin 16

build/gen/portrait_%.c: res/portraits/%.png | build/gen
	$(PNG2ASSET) $< -o $@ $(PICFLAGS)

build/gen/district_%.c: res/districts/%.png | build/gen
	$(PNG2ASSET) $< -o $@ $(TILEFLAGS)

build/gen/backdrop_%.c: res/backdrops/%.png | build/gen
	$(PNG2ASSET) $< -o $@ $(PICFLAGS)

build/gen/ending_%.c: res/endings/%.png | build/gen
	$(PNG2ASSET) $< -o $@ $(PICFLAGS)

build/gen/duel_%.c: res/duel/%.png | build/gen
	$(PNG2ASSET) $< -o $@ $(PICFLAGS)

build/gen/%.c: res/%.png | build/gen
	$(PNG2ASSET) $< -o $@ $(TILEFLAGS)

build/obj/gen_%.o: build/gen/%.c | build/obj
	$(LCC) $(LCCFLAGS) $(CFLAGS) -c -o $@ $<

build/obj/%.o: src/%.c src/*.h src/songs/*.h build/gen/balance.h $(GEN_C) | build/obj
	$(LCC) $(LCCFLAGS) $(CFLAGS) -c -o $@ $<

build/obj/songs_%.o: src/songs/%.c src/songs/%.h src/hUGEDriver.h | build/obj
	$(LCC) $(LCCFLAGS) $(CFLAGS) -c -o $@ $<

$(ROM): $(OBJS)
	$(LCC) $(LCCFLAGS) $(CFLAGS) -o $@ $(OBJS)
	@$(GBDK_HOME)bin/romusage $(ROM:.gbc=.map) -g 2>/dev/null | tail -n 25 || true

run: $(ROM)
	@(command -v emulicious && emulicious $(ROM)) || (command -v sameboy && sameboy $(ROM)) || (command -v mgba-qt && mgba-qt $(ROM)) || echo "Open $(ROM) in your emulator"

clean:
	rm -rf build

.PHONY: all run clean
.SECONDARY:
