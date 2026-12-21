#ifndef SCANLINE_COLORS_CONFIG_H
#define SCANLINE_COLORS_CONFIG_H

// Turns the Scanline Colors section of Project Settings into 0/1 flags.
// GB Studio writes those settings to data/states_defines.h. A ticked
// checkbox is written as an empty define ("#define SLC_BG_PALETTE_1") and an
// unticked one is left out. A define set to 1 also counts as on, and one that
// is missing or set to 0 counts as off.
//
// The test (X + 0) is true for 1. (0 - X - 1 == 1) is true only when X is
// empty, because it becomes (0 - - 1 == 1).

#include "data/states_defines.h"

// Palette color to change: 0-3 = GB Studio Color 1-4
#ifndef SLC_COLOR
#define SLC_COLOR 0
#endif

// Background palettes: GB Studio Color 1-4 -> hardware slot 0-3
#define SLC_BG_BASE (0x80 | ((SLC_COLOR) << 1))

// Sprite palettes: GB Studio fills them as [transparent, Color 1, Color 2, Color 4],
// so Color 3 has no slot and is never written to sprites
#if (SLC_COLOR) == 2
#define SLC_OBJ_COLOR_OK 0
#define SLC_OBJ_BASE 0x80
#elif (SLC_COLOR) == 3
#define SLC_OBJ_COLOR_OK 1
#define SLC_OBJ_BASE (0x80 | (3 << 1))
#else
#define SLC_OBJ_COLOR_OK 1
#define SLC_OBJ_BASE (0x80 | (((SLC_COLOR) + 1) << 1))
#endif

#if defined(SLC_BG_PALETTE_1) && ((SLC_BG_PALETTE_1 + 0) || (0 - SLC_BG_PALETTE_1 - 1 == 1))
#define SLC_BG1 1
#else
#define SLC_BG1 0
#endif

#if defined(SLC_BG_PALETTE_2) && ((SLC_BG_PALETTE_2 + 0) || (0 - SLC_BG_PALETTE_2 - 1 == 1))
#define SLC_BG2 1
#else
#define SLC_BG2 0
#endif

#if defined(SLC_BG_PALETTE_3) && ((SLC_BG_PALETTE_3 + 0) || (0 - SLC_BG_PALETTE_3 - 1 == 1))
#define SLC_BG3 1
#else
#define SLC_BG3 0
#endif

#if defined(SLC_BG_PALETTE_4) && ((SLC_BG_PALETTE_4 + 0) || (0 - SLC_BG_PALETTE_4 - 1 == 1))
#define SLC_BG4 1
#else
#define SLC_BG4 0
#endif

#if defined(SLC_BG_PALETTE_5) && ((SLC_BG_PALETTE_5 + 0) || (0 - SLC_BG_PALETTE_5 - 1 == 1))
#define SLC_BG5 1
#else
#define SLC_BG5 0
#endif

#if defined(SLC_BG_PALETTE_6) && ((SLC_BG_PALETTE_6 + 0) || (0 - SLC_BG_PALETTE_6 - 1 == 1))
#define SLC_BG6 1
#else
#define SLC_BG6 0
#endif

#if defined(SLC_BG_PALETTE_7) && ((SLC_BG_PALETTE_7 + 0) || (0 - SLC_BG_PALETTE_7 - 1 == 1))
#define SLC_BG7 1
#else
#define SLC_BG7 0
#endif

#if defined(SLC_BG_PALETTE_8) && ((SLC_BG_PALETTE_8 + 0) || (0 - SLC_BG_PALETTE_8 - 1 == 1))
#define SLC_BG8 1
#else
#define SLC_BG8 0
#endif

#if defined(SLC_OBJ_PALETTE_1) && ((SLC_OBJ_PALETTE_1 + 0) || (0 - SLC_OBJ_PALETTE_1 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ1 1
#else
#define SLC_OBJ1 0
#endif

#if defined(SLC_OBJ_PALETTE_2) && ((SLC_OBJ_PALETTE_2 + 0) || (0 - SLC_OBJ_PALETTE_2 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ2 1
#else
#define SLC_OBJ2 0
#endif

#if defined(SLC_OBJ_PALETTE_3) && ((SLC_OBJ_PALETTE_3 + 0) || (0 - SLC_OBJ_PALETTE_3 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ3 1
#else
#define SLC_OBJ3 0
#endif

#if defined(SLC_OBJ_PALETTE_4) && ((SLC_OBJ_PALETTE_4 + 0) || (0 - SLC_OBJ_PALETTE_4 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ4 1
#else
#define SLC_OBJ4 0
#endif

#if defined(SLC_OBJ_PALETTE_5) && ((SLC_OBJ_PALETTE_5 + 0) || (0 - SLC_OBJ_PALETTE_5 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ5 1
#else
#define SLC_OBJ5 0
#endif

#if defined(SLC_OBJ_PALETTE_6) && ((SLC_OBJ_PALETTE_6 + 0) || (0 - SLC_OBJ_PALETTE_6 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ6 1
#else
#define SLC_OBJ6 0
#endif

#if defined(SLC_OBJ_PALETTE_7) && ((SLC_OBJ_PALETTE_7 + 0) || (0 - SLC_OBJ_PALETTE_7 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ7 1
#else
#define SLC_OBJ7 0
#endif

#if defined(SLC_OBJ_PALETTE_8) && ((SLC_OBJ_PALETTE_8 + 0) || (0 - SLC_OBJ_PALETTE_8 - 1 == 1)) && SLC_OBJ_COLOR_OK
#define SLC_OBJ8 1
#else
#define SLC_OBJ8 0
#endif

#endif
