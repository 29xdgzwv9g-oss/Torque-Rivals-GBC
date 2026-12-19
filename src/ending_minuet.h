/* Four-channel ending arrangement of Menuet, BWV Anh. 115.
 * Generated from data/music/bwv-anh-115-menuet.mid with tools/midi_to_title4.py.
 * Channel 2 is filled with the bass an octave up wherever the MIDI has no inner note,
 * so the two-hand minuet still uses all four Game Boy voices.
 * Noise hits: 1 tick, 2 snare, 3 kick.
 */
#ifndef ENDING_MINUET_H
#define ENDING_MINUET_H

static const uint8_t ending_lead_pat[] = {
    N(nAs,5),26, N(nA,5),25, N(nG,5),26, N(nA,5),25, N(nD,5),26, N(nD,5),26, N(nG,5),25, N(nG,4),13,
    N(nA,4),13, N(nAs,4),13, N(nC,5),12, N(nD,5),77, N(nDs,5),26, N(nF,5),13, N(nDs,5),12, N(nD,5),13,
    N(nC,5),13, N(nD,5),26, N(nDs,5),12, N(nD,5),13, N(nC,5),13, N(nAs,4),13, N(nC,5),25, N(nD,5),13,
    N(nC,5),13, N(nAs,4),13, N(nC,5),13, N(nA,4),76, N(nAs,5),26, N(nA,5),26, N(nG,5),25, N(nA,5),26,
    N(nD,5),25, N(nD,5),26, N(nG,5),26, N(nG,4),12, N(nA,4),13, N(nAs,4),13, N(nC,5),13, N(nD,5),77,
    N(nF,5),25, N(nG,5),13, N(nF,5),13, N(nDs,5),13, N(nD,5),12, N(nDs,5),26, N(nF,5),13, N(nDs,5),12,
    N(nD,5),13, N(nC,5),13, N(nD,5),26, N(nG,5),25, N(nC,5),26, N(nAs,4),77, N(nD,5),25, N(nAs,4),13,
    N(nC,5),13, N(nD,5),13, N(nE,5),12, N(nF,5),26, N(nG,5),26, N(nA,5),25, N(nAs,5),26, N(nG,5),13,
    N(nA,5),12, N(nAs,5),13, N(nG,5),13, N(nA,5),26, N(nG,5),12, N(nA,5),13, N(nF,5),26, N(nF,4),13,
    N(nG,4),12, N(nA,4),13, N(nAs,4),13, N(nC,5),13, N(nD,5),13, N(nDs,5),25, N(nD,5),26, N(nC,5),25,
    N(nF,5),26, N(nAs,4),26, N(nA,4),25, N(nAs,4),77, N(nG,4),26, N(nD,5),12, N(nC,5),13, N(nD,5),26,
    N(nG,4),25, N(nDs,5),13, N(nD,5),13, N(nDs,5),26, N(nG,4),12, N(nD,5),13, N(nFs,4),13, N(nC,5),13,
    N(nG,4),13, N(nAs,4),12, N(nA,4),52, N(nFs,3),12, N(nE,3),13, N(nD,4),13, N(nE,4),13, N(nFs,4),13,
    N(nG,4),12, N(nA,4),13, N(nAs,4),13, N(nC,5),26, N(nAs,4),25, N(nA,4),26, N(nAs,4),13, N(nC,5),6,
    N(nD,5),6, N(nG,4),26, N(nFs,4),26, N(nG,4),76, END };

static const uint8_t ending_harm_pat[] = {
    N(nG,4),77, N(nF,4),77, N(nDs,4),76, N(nD,4),26, N(nA,4),13, N(nC,5),13, N(nAs,4),12, N(nA,4),13,
    N(nAs,3),51, N(nA,4),26, N(nAs,4),51, N(nG,4),26, N(nA,4),25, N(nFs,4),26, N(nG,4),26, N(nD,4),25,
    N(nD,5),13, N(nC,5),13, N(nAs,4),13, N(nE,4),12, N(nG,4),77, N(nF,4),77, N(nDs,4),77, N(nD,4),25,
    N(nA,4),13, N(nC,5),13, N(nB,4),13, N(nA,4),13, N(nD,4),51, N(nG,4),25, N(nC,5),26, N(nA,4),25,
    N(nF,4),26, N(nAs,4),26, N(nDs,4),25, N(nA,3),26, N(nD,4),77, N(nAs,4),25, N(nF,4),13, N(nAs,4),38,
    N(nA,4),26, N(nG,4),26, N(nF,4),25, N(nG,4),26, N(nE,4),25, N(nC,4),26, N(nF,4),51, R,26,
    N(nA,4),25, N(nG,4),26, N(nF,4),26, N(nG,4),25, N(nF,4),26, N(nDs,4),25, N(nD,4),26, N(nDs,4),26,
    N(nF,4),25, N(nAs,3),26, N(nD,5),25, N(nC,5),26, N(nD,4),77, N(nC,5),77, N(nAs,4),25, N(nA,4),26,
    N(nD,4),13, N(nG,4),12, N(nD,5),26, N(nE,4),13, N(nG,4),13, R,25, N(nA,3),13, N(nD,4),38,
    R,26, N(nDs,4),26, N(nD,4),25, N(nC,4),26, N(nAs,3),25, N(nC,4),26, N(nD,4),102, END };

static const uint8_t ending_bass_pat[] = {
    N(nG,3),77, N(nF,3),77, N(nDs,3),76, N(nD,3),26, N(nD,4),13, N(nC,4),13, N(nAs,3),12, N(nA,3),13,
    N(nG,3),51, N(nA,3),26, N(nAs,3),51, N(nG,3),26, N(nA,3),25, N(nFs,3),26, N(nG,3),26, N(nD,3),25,
    N(nD,4),13, N(nC,4),13, N(nAs,3),13, N(nA,3),12, N(nG,3),77, N(nF,3),77, N(nDs,3),77, N(nD,3),25,
    N(nD,4),13, N(nC,4),13, N(nB,3),13, N(nA,3),13, N(nB,3),51, N(nG,3),25, N(nC,4),26, N(nA,3),25,
    N(nF,3),26, N(nAs,3),26, N(nDs,3),25, N(nF,3),26, N(nAs,3),25, N(nAs,2),52, N(nAs,3),76, N(nA,3),26,
    N(nG,3),26, N(nF,3),25, N(nG,3),26, N(nE,3),25, N(nC,3),26, N(nF,3),51, R,26, N(nA,3),25,
    N(nG,3),26, N(nF,3),26, N(nG,3),25, N(nF,3),26, N(nDs,3),25, N(nD,3),26, N(nDs,3),26, N(nF,3),25,
    N(nAs,2),26, N(nD,4),25, N(nC,4),26, N(nB,3),77, N(nC,4),77, N(nAs,3),25, N(nA,3),26, N(nG,3),25,
    N(nD,4),26, N(nA,3),13, N(nG,3),13, R,25, N(nD,3),51, R,26, N(nDs,3),26, N(nD,3),25,
    N(nC,3),26, N(nAs,2),25, N(nC,3),26, N(nD,3),26, N(nG,3),25, N(nG,2),51, END };

static const uint8_t ending_noise_pat[] = {
    3,3, 0,23, 1,2, 0,23, 1,2, 0,24, 3,3, 0,22,
    1,2, 0,24, 1,2, 0,24, 3,3, 0,22, 1,2, 0,24,
    1,2, 0,23, 3,3, 0,23, 1,2, 0,24, 1,2, 0,23,
    2,3, 0,23, 1,2, 0,23, 1,2, 0,24, 3,3, 0,23,
    1,2, 0,23, 1,2, 0,24, 3,3, 0,22, 1,2, 0,24,
    1,2, 0,24, 3,3, 0,22, 1,2, 0,24, 1,2, 0,23,
    3,3, 0,23, 1,2, 0,24, 1,2, 0,23, 3,3, 0,23,
    1,2, 0,23, 1,2, 0,24, 3,3, 0,23, 1,2, 0,23,
    1,2, 0,24, 3,3, 0,22, 1,2, 0,24, 1,2, 0,24,
    2,3, 0,22, 1,2, 0,24, 1,2, 0,23, 3,3, 0,23,
    1,2, 0,23, 1,2, 0,24, 3,3, 0,23, 1,2, 0,23,
    2,3, 0,23, 2,3, 0,22, 1,2, 0,50, 3,3, 0,22,
    1,2, 0,24, 1,2, 0,23, 3,3, 0,23, 1,2, 0,24,
    1,2, 0,23, 3,3, 0,23, 1,2, 0,23, 1,2, 0,24,
    3,3, 0,23, 1,2, 0,23, 1,2, 0,24, 3,3, 0,22,
    1,2, 0,24, 1,2, 0,24, 3,3, 0,22, 1,2, 0,24,
    1,2, 0,23, 3,3, 0,23, 1,2, 0,24, 1,2, 0,23,
    3,3, 0,23, 1,2, 0,23, 1,2, 0,24, 2,3, 0,23,
    1,2, 0,23, 1,2, 0,24, 3,3, 0,22, 1,2, 0,24,
    1,2, 0,24, 3,3, 0,22, 1,2, 0,24, 1,2, 0,23,
    3,3, 0,23, 1,2, 0,24, 1,2, 0,23, 3,3, 0,23,
    1,2, 0,23, 1,2, 0,24, 3,3, 0,23, 1,2, 0,23,
    1,2, 0,24, 3,3, 0,22, 1,2, 0,24, 1,2, 0,24,
    2,3, 0,22, 1,2, 0,49, END };

static const Seq ending_lead[] = { {ending_lead_pat, 0}, {0, 0} };
static const Seq ending_harm[] = { {ending_harm_pat, 0}, {0, 0} };
static const Seq ending_bass[] = { {ending_bass_pat, 0}, {0, 0} };
static const Seq ending_noise[] = { {ending_noise_pat, 0}, {0, 0} };

#endif
