#pragma bank 255

#include <gbdk/platform.h>

#include "data/states_defines.h"

#include "data_manager.h"

#include "math.h"
#include "scroll.h"
#include "gbs_types.h"
#include "vm.h"
#include "game_time.h"

#include "ui.h"

#include "gradient.h"

UBYTE gradient_point_lines[GRADIENT_MAX_POINTS];
UWORD gradient_point_colors[GRADIENT_MAX_POINTS];
UBYTE gradient_point_count = 0;
UBYTE gradient_point_index = 0;

// Writes colour 0 of background palette p
#define GRADIENT_SET_PAL(p, c) \
    BCPS_REG = ((p) << 3) | 0x80; \
    BCPD_REG = (UBYTE)(c); \
    BCPD_REG = (UBYTE)((c) >> 8);

/*
    The colour for scanline L is written during the HBlank of line L-1,
    so the interrupt for table entry i fires at LYC = line[i] - 1.
    Entry 0 (scanline 0) is written at the start of VBlank (LYC = 144).
*/
void gradient_LCD_isr(void) NONBANKED {
    UBYTE next;

    if (LYC_REG >= GRADIENT_FRAME_START_LYC) {
        gradient_point_index = 0;
    }

    while (gradient_point_index < gradient_point_count) {
        UWORD color = gradient_point_colors[gradient_point_index];

        // Outside VBlank, wait for HBlank before touching palettes
        if (LY_REG < GRADIENT_FRAME_START_LYC) {
            while (STAT_REG & STATF_BUSY);
        }

#ifdef REPLACE_PALETTE_0
        GRADIENT_SET_PAL(0, color)
#endif
#ifdef REPLACE_PALETTE_1
        GRADIENT_SET_PAL(1, color)
#endif
#ifdef REPLACE_PALETTE_2
        GRADIENT_SET_PAL(2, color)
#endif
#ifdef REPLACE_PALETTE_3
        GRADIENT_SET_PAL(3, color)
#endif
#ifdef REPLACE_PALETTE_4
        GRADIENT_SET_PAL(4, color)
#endif
#ifdef REPLACE_PALETTE_5
        GRADIENT_SET_PAL(5, color)
#endif
#ifdef REPLACE_PALETTE_6
        GRADIENT_SET_PAL(6, color)
#endif
#ifdef REPLACE_PALETTE_7
        GRADIENT_SET_PAL(7, color)
#endif

        gradient_point_index++;
        if (gradient_point_index >= gradient_point_count) break;

        next = gradient_point_lines[gradient_point_index] - 1;
        LYC_REG = next;

        // Normal case: the next change is still ahead (or the interrupt
        // for it is already pending), so wait for it.
        if (LY_REG >= GRADIENT_FRAME_START_LYC || LY_REG <= next) return;

        // The line was already passed (interrupt ran late): apply it now
        // instead of losing sync until the next frame.
    }

    LYC_REG = GRADIENT_FRAME_START_LYC;
}
