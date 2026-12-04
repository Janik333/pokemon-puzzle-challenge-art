#ifndef GRADIENT_H
#define GRADIENT_H

#pragma bank 255

#include "gbs_types.h"
#include "vm.h"

// Number of independent gradients that can be defined (e.g. sky + water)
#define GRADIENT_MAX_REGIONS     4

// Visible screen height in scanlines
#define GRADIENT_SCREEN_LINES    144u

// Minimum number of scanlines between two colour changes.
// Keeps the scanline interrupt from firing on consecutive lines,
// which the CPU cannot keep up with.
#define GRADIENT_MIN_LINES       2u

// Size of the precomputed colour-change table
#define GRADIENT_MAX_POINTS      80

// LYC value used to start a new frame (first line of VBlank)
#define GRADIENT_FRAME_START_LYC 144u

typedef struct gradient_region_t {
    UBYTE active;
    UBYTE start;      // first scanline of the gradient (0-143)
    UBYTE end;        // last scanline of the gradient (0-143, inclusive)
    UWORD from;       // RGB555 colour at start
    UWORD to;         // RGB555 colour at end
} gradient_region_t;

extern gradient_region_t gradient_regions[GRADIENT_MAX_REGIONS];

// Colour-change table built from the regions:
// gradient_point_colors[i] is shown from scanline gradient_point_lines[i] onwards.
// Entry 0 is always scanline 0.
extern UBYTE gradient_point_lines[GRADIENT_MAX_POINTS];
extern UWORD gradient_point_colors[GRADIENT_MAX_POINTS];
extern UBYTE gradient_point_count;
extern UBYTE gradient_point_index;
extern UBYTE gradient_fx_enabled;

void gradient_LCD_isr(void) NONBANKED;

#endif
