#ifndef SCANLINE_COLORS_H
#define SCANLINE_COLORS_H

#pragma bank 255

#include "gbs_types.h"
#include "vm.h"

// Which palettes and which color are changed is set in the
// Scanline Colors section of Project Settings (see scanline_colors_config.h).

// Number of color changes (gradients or hard changes) that can be set at once.
// Each one is identified by its Start Y. Each costs 8 bytes of RAM.
// When all are in use, further Set Scanline Color events are ignored.
#define SLC_MAX_REGIONS     16

// Visible screen height in scanlines
#define SLC_SCREEN_LINES    144u

// Minimum number of scanlines between two color writes.
// Keeps the scanline interrupt from firing on consecutive lines,
// which the CPU cannot keep up with.
#define SLC_MIN_LINES       2u

// Size of the precomputed color-write table.
// With writes at least SLC_MIN_LINES apart there can never be
// more than 144 / 2 = 72 of them in one frame.
#define SLC_MAX_POINTS      72

// LYC value used to start a new frame (first line of VBlank)
#define SLC_FRAME_START_LYC 144u

typedef struct slc_region_t {
    UBYTE active;
    UBYTE key;        // Start Y exactly as given in the event, used to find it again
    UBYTE start;      // first scanline (0-143), the smaller of Start Y and End Y
    UBYTE end;        // last scanline (0-143, inclusive); == start for a hard change
    UWORD from;       // RGB555 color at start
    UWORD to;         // RGB555 color at end; == from for a hard change
} slc_region_t;

extern slc_region_t slc_regions[SLC_MAX_REGIONS];

// Color-write table built from the regions:
// slc_point_colors[i] is shown from scanline slc_point_lines[i] onwards.
// Entry 0 is always scanline 0.
extern UBYTE slc_point_lines[SLC_MAX_POINTS];
extern UWORD slc_point_colors[SLC_MAX_POINTS];
extern UBYTE slc_point_count;
extern UBYTE slc_point_index;
extern UBYTE slc_enabled;

void slc_LCD_isr(void) NONBANKED;

#endif
