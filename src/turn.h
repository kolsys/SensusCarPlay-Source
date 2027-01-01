#pragma once
// The next turn of the phone's route: guidance.h makes it of the phone's messages, under.h has the car draw its sign and writes the words.
// The numbers of a sign are the car's own, after SensusAndroidAutoPlus by aaayd (GPL-3.0).
typedef unsigned char hud_u8;
typedef unsigned short hud_char;                       /* UTF-16 code unit: as wchar_t is in the radio, and the same in the tests on a computer */
typedef unsigned int hud_u32;
enum { HUD_LANES = 12 };
/* `turn` is another number whenever the picture is another one; the words may change under the same number. */
typedef struct {
  hud_u32 active, turn;
  int arrow;                                           /* 0: no picture, only the words */
  int symbol, direction, keep_left, link, plot, route; /* the car's own numbers for a sign */
  int lanes, lanes_left;                               /* not told by the phone: always 0 */
  hud_u8 open[HUD_LANES], take[HUD_LANES], best[HUD_LANES];
  hud_char label[32], far[32], road[64], line[128];    /* the first three for the driver display, the last for the windshield */
} hud_turn;
