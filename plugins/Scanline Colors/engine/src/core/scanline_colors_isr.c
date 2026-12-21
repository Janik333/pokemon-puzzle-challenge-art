#pragma bank 255

#include <gbdk/platform.h>

#include "gbs_types.h"
#include "vm.h"

#include "scanline_colors.h"
#include "scanline_colors_config.h"

UBYTE slc_point_lines[SLC_MAX_POINTS];
UWORD slc_point_colors[SLC_MAX_POINTS];
UBYTE slc_point_count = 0;
UBYTE slc_point_index = 0;

/*
    The color for scanline L is written during the HBlank of line L-1,
    so the interrupt for table entry i fires at LYC = line[i] - 1.
    Entry 0 (scanline 0) is written at the start of VBlank (LYC = 144).

    Which palettes are written, and which color slot, is fixed at build
    time from Project Settings, so each write below is just three register
    stores with no checks. The (UBYTE) casts on the index values stop SDCC
    warning "overflow in implicit constant conversion" when it folds 0x80 | ...

    GB Studio's own palette code (fades, palette events) streams colors
    through the same index registers (BCPS/OCPS) with auto-increment. This
    interrupt can land in the middle of that, so it saves both index
    registers on entry and puts them back before returning.
*/
void slc_LCD_isr(void) NONBANKED {
    UBYTE next;
    UBYTE saved_bcps = BCPS_REG;
    UBYTE saved_ocps = OCPS_REG;

    // Start of a frame: the VBlank trigger, or an interrupt that ran so
    // late it landed in VBlank. Either way, start again from line 0.
    if (LYC_REG >= SLC_FRAME_START_LYC || LY_REG >= SLC_FRAME_START_LYC) {
        slc_point_index = 0;
    }

    while (slc_point_index < slc_point_count) {
        // Prepare everything before waiting, so the HBlank is only spent writing
        UWORD color = slc_point_colors[slc_point_index];
        UBYTE lo = (UBYTE)color;
        UBYTE hi = (UBYTE)(color >> 8);

        // Outside VBlank, wait for HBlank before touching palettes
        if (LY_REG < SLC_FRAME_START_LYC) {
            while (STAT_REG & STATF_BUSY);
        }

        // Background palettes
#if SLC_BG1
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (0 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif
#if SLC_BG2
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (1 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif
#if SLC_BG3
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (2 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif
#if SLC_BG4
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (3 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif
#if SLC_BG5
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (4 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif
#if SLC_BG6
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (5 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif
#if SLC_BG7
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (6 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif
#if SLC_BG8
        BCPS_REG = (UBYTE)(SLC_BG_BASE | (7 << 3));
        BCPD_REG = lo;
        BCPD_REG = hi;
#endif

        // Sprite palettes
#if SLC_OBJ1
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (0 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif
#if SLC_OBJ2
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (1 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif
#if SLC_OBJ3
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (2 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif
#if SLC_OBJ4
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (3 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif
#if SLC_OBJ5
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (4 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif
#if SLC_OBJ6
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (5 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif
#if SLC_OBJ7
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (6 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif
#if SLC_OBJ8
        OCPS_REG = (UBYTE)(SLC_OBJ_BASE | (7 << 3));
        OCPD_REG = lo;
        OCPD_REG = hi;
#endif

        slc_point_index++;
        if (slc_point_index >= slc_point_count) break;

        next = slc_point_lines[slc_point_index] - 1;

        if (LY_REG >= SLC_FRAME_START_LYC) {
            // In VBlank. Normally entry 0 was just written; if not, this
            // frame's writes fell behind into VBlank, so start the next
            // frame over from entry 0 instead of carrying on mid-table.
            if (slc_point_index != 1) {
                slc_point_index = 0;
                continue;
            }
            LYC_REG = next;
            break;
        }

        LYC_REG = next;

        // Normal case: the next change is still ahead (or the interrupt
        // for it is already pending), so wait for it.
        if (LY_REG <= next) {
            BCPS_REG = saved_bcps;
            OCPS_REG = saved_ocps;
            return;
        }

        // The line was already passed (interrupt ran late): apply it now
        // instead of losing sync until the next frame.
    }

    if (slc_point_index >= slc_point_count) {
        LYC_REG = SLC_FRAME_START_LYC;
    }

    BCPS_REG = saved_bcps;
    OCPS_REG = saved_ocps;
}
