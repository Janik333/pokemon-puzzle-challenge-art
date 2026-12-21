#pragma bank 255

#include <stddef.h>
#include <gbdk/platform.h>

#include "data_manager.h"
#include "gbs_types.h"
#include "interrupts.h"
#include "parallax.h"
#include "fade_manager.h"
#include "scanline_colors.h"

slc_region_t slc_regions[SLC_MAX_REGIONS];
UBYTE slc_enabled = 0;

static UBYTE build_count;

static UBYTE channel_lerp(UBYTE c0, UBYTE c1, UBYTE k, UBYTE steps) {
    if (steps == 0) return c0;
    return (UBYTE)((WORD)c0 + (((WORD)c1 - (WORD)c0) * (WORD)k) / (WORD)steps);
}

static UBYTE channel_delta(UBYTE c0, UBYTE c1) {
    return (c0 > c1) ? (c0 - c1) : (c1 - c0);
}

// Appends a color write at the given scanline to the table being built
static void add_point(UBYTE line, UWORD color) {
    if (build_count) {
        UBYTE last = build_count - 1;
        // No visible change, skip
        if (slc_point_colors[last] == color) return;
        // Too close to the previous write: replace it instead
        if (line < (UBYTE)(slc_point_lines[last] + SLC_MIN_LINES)) {
            slc_point_colors[last] = color;
            if (last && slc_point_colors[last - 1] == color) build_count--;
            return;
        }
    }
    if (build_count < SLC_MAX_POINTS) {
        slc_point_lines[build_count] = line;
        slc_point_colors[build_count] = color;
        build_count++;
    }
}

static void add_region(slc_region_t * region) {
    UBYTE start = region->start;
    UBYTE height = region->end - start + 1;

    // A region that starts later overrides anything below its start
    while (build_count > 1 && slc_point_lines[build_count - 1] >= start) {
        build_count--;
    }

    UBYTE r0 = region->from & 0x1F;
    UBYTE g0 = (region->from >> 5) & 0x1F;
    UBYTE b0 = (region->from >> 10) & 0x1F;
    UBYTE r1 = region->to & 0x1F;
    UBYTE g1 = (region->to >> 5) & 0x1F;
    UBYTE b1 = (region->to >> 10) & 0x1F;

    // One band per distinct color, limited by the available height
    UBYTE bands = channel_delta(r0, r1);
    UBYTE d = channel_delta(g0, g1);
    if (d > bands) bands = d;
    d = channel_delta(b0, b1);
    if (d > bands) bands = d;
    bands++;

    UBYTE max_bands = height / SLC_MIN_LINES;
    if (max_bands == 0) max_bands = 1;
    if (bands > max_bands) bands = max_bands;

    // Too short for more than one band (2-3 lines): still end on the To color.
    // add_point merges the two if they are closer than SLC_MIN_LINES.
    if (bands == 1 && region->from != region->to) {
        add_point(start, region->from);
        add_point(region->end, region->to);
        return;
    }

    for (UBYTE k = 0; k < bands; k++) {
        UBYTE line = start + (UBYTE)(((UWORD)k * height) / bands);
        UBYTE r = channel_lerp(r0, r1, k, bands - 1);
        UBYTE g = channel_lerp(g0, g1, k, bands - 1);
        UBYTE b = channel_lerp(b0, b1, k, bands - 1);
        add_point(line, ((UWORD)b << 10) | ((UWORD)g << 5) | r);
    }
}

// Rebuilds the color-write table from all active regions
static void rebuild_table(void) {
    UBYTE done[SLC_MAX_REGIONS];
    UBYTE i;

    // Stop the ISR from reading the table while it is rebuilt
    CRITICAL {
        slc_point_count = 0;
        slc_point_index = 0;
    }

    build_count = 0;
    for (i = 0; i < SLC_MAX_REGIONS; i++) done[i] = FALSE;

    // Process regions from top to bottom of the screen
    for (;;) {
        BYTE best = -1;
        for (i = 0; i < SLC_MAX_REGIONS; i++) {
            if (done[i] || !slc_regions[i].active) continue;
            if (best < 0 || slc_regions[i].start < slc_regions[(UBYTE)best].start) best = i;
        }
        if (best < 0) break;
        done[(UBYTE)best] = TRUE;

        // Above the first region: use its start color from scanline 0
        if (build_count == 0) {
            slc_point_lines[0] = 0;
            slc_point_colors[0] = slc_regions[(UBYTE)best].from;
            build_count = 1;
        }
        add_region(&slc_regions[(UBYTE)best]);
    }

    CRITICAL {
        slc_point_count = build_count;
        slc_point_index = 0;
        if (slc_enabled) LYC_REG = SLC_FRAME_START_LYC;
    }
}

/**
    Sets the color change that starts at start_line. If one already starts
    there it is replaced, otherwise a new one is added.

    VM_PUSH_CONST start_line
    VM_PUSH_CONST end_line      (== start_line for a hard change)
    VM_PUSH_CONST start_color
    VM_PUSH_CONST end_color     (== start_color for a hard change)
    VM_CALL_NATIVE b_slc_set_color, _slc_set_color
 */
void slc_set_color(SCRIPT_CTX * THIS) OLDCALL BANKED {
    int16_t start = *(int16_t *)VM_REF_TO_PTR(FN_ARG3);
    int16_t end = *(int16_t *)VM_REF_TO_PTR(FN_ARG2);
    uint16_t start_color = *(uint16_t *)VM_REF_TO_PTR(FN_ARG1);
    uint16_t end_color = *(uint16_t *)VM_REF_TO_PTR(FN_ARG0);
    UBYTE i;
    UBYTE key;

    if (start < 0) start = 0;
    if (end < 0) end = 0;
    if (start > SLC_SCREEN_LINES - 1) start = SLC_SCREEN_LINES - 1;
    if (end > SLC_SCREEN_LINES - 1) end = SLC_SCREEN_LINES - 1;

    // Remember Start Y as given, so Set and Clear find this change by it
    // even when End Y is above Start Y
    key = (UBYTE)start;

    // Allow start/end to be given in either order
    if (end < start) {
        int16_t tmp = start;
        start = end;
        end = tmp;
        uint16_t tmp_color = start_color;
        start_color = end_color;
        end_color = tmp_color;
    }

    // Find the region that already starts on this line, or a free one
    slc_region_t * region = NULL;
    for (i = 0; i < SLC_MAX_REGIONS; i++) {
        if (slc_regions[i].active && slc_regions[i].key == key) {
            region = &slc_regions[i];
            break;
        }
    }
    if (region == NULL) {
        for (i = 0; i < SLC_MAX_REGIONS; i++) {
            if (!slc_regions[i].active) {
                region = &slc_regions[i];
                break;
            }
        }
    }
    // All slots in use: ignore
    if (region == NULL) return;

    region->key = key;
    region->start = (UBYTE)start;
    region->end = (UBYTE)end;
    region->from = start_color;
    region->to = end_color;
    region->active = TRUE;

    rebuild_table();
}

/**
    Removes the color change that starts at start_line, or all of them
    when start_line is -1.

    VM_PUSH_CONST start_line
    VM_CALL_NATIVE b_slc_clear, _slc_clear
 */
void slc_clear(SCRIPT_CTX * THIS) OLDCALL BANKED {
    int16_t line = *(int16_t *)VM_REF_TO_PTR(FN_ARG0);

    for (UBYTE i = 0; i < SLC_MAX_REGIONS; i++) {
        if (line < 0 || slc_regions[i].key == (UBYTE)line) {
            slc_regions[i].active = FALSE;
        }
    }

    rebuild_table();
}

// VM_CALL_NATIVE b_slc_enable, _slc_enable
void slc_enable(SCRIPT_CTX * THIS) OLDCALL BANKED {
    THIS;

    CRITICAL {
        // Take over the scanline interrupt from the scene's own handlers.
        // simple_LCD_isr stays installed: it steps aside while slc_enabled
        // is set (see interrupts.c) and takes over again on Disable.
        remove_LCD(parallax_LCD_isr);
        remove_LCD(fullscreen_LCD_isr);
        LCDC_REG &= ~LCDCF_BG8000;   // fullscreen_LCD_isr may have left this set

        remove_LCD(slc_LCD_isr);
        add_LCD(slc_LCD_isr);

        slc_enabled = TRUE;
        slc_point_index = 0;
        LYC_REG = SLC_FRAME_START_LYC;
    }
}

// VM_CALL_NATIVE b_slc_disable, _slc_disable
void slc_disable(SCRIPT_CTX * THIS) OLDCALL BANKED {
    THIS;

    // Hand the scanline interrupt back to the scene's own handler,
    // the same way GB Studio installs it when a scene loads
    CRITICAL {
        remove_LCD(slc_LCD_isr);
        remove_LCD(simple_LCD_isr);
        remove_LCD(parallax_LCD_isr);
        remove_LCD(fullscreen_LCD_isr);

        switch (scene_LCD_type) {
            case LCD_parallax:
                add_LCD(parallax_LCD_isr);
                break;
            case LCD_fullscreen:
                add_LCD(fullscreen_LCD_isr);
                break;
            default:
                add_LCD(simple_LCD_isr);
                break;
        }

        slc_enabled = FALSE;
        LYC_REG = 0u;
    }

    // Put back the palette colors the effect overwrote, from GB Studio's own
    // palette data (at the current fade level)
    fade_applypalettechange();
}
