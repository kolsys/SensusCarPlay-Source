/* wire.h - the piece of memory that the receiver (src/hud.h) and its helper in the car's DIMManager.exe (hud/helper.c) share.
 * Ported from SensusAndroidAutoPlus by aaayd (GPL-3.0). */
#pragma once

typedef unsigned char hud_u8;
typedef unsigned short hud_char;                       /* UTF-16 code unit: same layout as WinCE wchar_t (-fshort-wchar) and identical on host tests */
typedef unsigned int hud_u32;

#define HUD_HELPER 2                                   /* raised with every change of the helper or of this file */
#define HUD_SHARE L"SensusCarPlay_hud"
enum { HUD_MAGIC = 0x53434831, HUD_SHARE_SIZE = 4096, HUD_LANES = 12 };

/* the helper's state */
enum { HUD_NONE, HUD_LOOKING, HUD_READY, HUD_REFUSED, HUD_FAULT };
/* why it refused */
enum { WHY_NOTHING, WHY_PROGRAM, WHY_CODE, WHY_IMPORTS, WHY_NO_NET, WHY_OBJECTS, WHY_LOST };

/* What is to be seen. `turn` is another number whenever the picture is another one; the words may change under the same number. */
typedef struct {
  hud_u32 active, turn;
  int arrow;                                           /* 0: no picture, only the words */
  int symbol, direction, keep_left, link, plot, route; /* the car's own numbers for a sign */
  int lanes, lanes_left;                               /* how many; 1: a turn back among them goes to the right, where one drives on the left */
  hud_u8 open[HUD_LANES], take[HUD_LANES], best[HUD_LANES]; /* of each lane the arrows on it, the one to follow, and whether it is one to be in */
  hud_char label[32], far[32], road[64], line[128];    /* the first three for the driver display, the last for the head-up display */
} hud_turn;

typedef struct {
  hud_u32 magic, helper;                               /* these two stay where they are in every version */
  /* the helper's */
  volatile hud_u32 beat, state, why, hud, dim, fault, fault_at, areas, pictures, shown; /* shown: 1 words, 2 the picture too */
  /* the app's */
  volatile hud_u32 app_beat, seq;                      /* seq is odd while `turn` is being written */
  hud_turn turn;
  volatile hud_u32 step;                               /* the helper's: how far its start came (helper.c, stay). Last, so that nothing else moves */
} hud_share;
typedef char hud_share_fits[sizeof(hud_share) <= HUD_SHARE_SIZE ? 1 : -1];
