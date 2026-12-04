#pragma bank 255

#include "data_manager.h"
#include "gbs_types.h"
#include "interrupts.h"
#include "gradient.h"

gradient_region_t gradient_regions[GRADIENT_MAX_REGIONS];
UBYTE gradient_fx_enabled = 0;

static UBYTE build_count;

static UBYTE channel_lerp(UBYTE c0, UBYTE c1, UBYTE k, UBYTE steps) {
    if (steps == 0) return c0;
    return (UBYTE)((WORD)c0 + (((WORD)c1 - (WORD)c0) * (WORD)k) / (WORD)steps);
}

static UBYTE channel_delta(UBYTE c0, UBYTE c1) {
    return (c0 > c1) ? (c0 - c1) : (c1 - c0);
}

// Appends a colour change at the given scanline to the table being built
static void add_point(UBYTE line, UWORD color) {
    if (build_count) {
        UBYTE last = build_count - 1;
        // No visible change, skip
        if (gradient_point_colors[last] == color) return;
        // Too close to the previous change: replace it instead
        if (line < (UBYTE)(gradient_point_lines[last] + GRADIENT_MIN_LINES)) {
            gradient_point_colors[last] = color;
            if (last && gradient_point_colors[last - 1] == color) build_count--;
            return;
        }
    }
    if (build_count < GRADIENT_MAX_POINTS) {
        gradient_point_lines[build_count] = line;
        gradient_point_colors[build_count] = color;
        build_count++;
    }
}

static void add_region(gradient_region_t * region) {
    UBYTE start = region->start;
    UBYTE height = region->end - start + 1;

    // A region that starts later overrides anything below its start
    while (build_count > 1 && gradient_point_lines[build_count - 1] >= start) {
        build_count--;
    }

    UBYTE r0 = region->from & 0x1F;
    UBYTE g0 = (region->from >> 5) & 0x1F;
    UBYTE b0 = (region->from >> 10) & 0x1F;
    UBYTE r1 = region->to & 0x1F;
    UBYTE g1 = (region->to >> 5) & 0x1F;
    UBYTE b1 = (region->to >> 10) & 0x1F;

    // One band per distinct colour, limited by the available height
    UBYTE bands = channel_delta(r0, r1);
    UBYTE d = channel_delta(g0, g1);
    if (d > bands) bands = d;
    d = channel_delta(b0, b1);
    if (d > bands) bands = d;
    bands++;

    UBYTE max_bands = height / GRADIENT_MIN_LINES;
    if (max_bands == 0) max_bands = 1;
    if (bands > max_bands) bands = max_bands;

    for (UBYTE k = 0; k < bands; k++) {
        UBYTE line = start + (UBYTE)(((UWORD)k * height) / bands);
        UBYTE r = channel_lerp(r0, r1, k, bands - 1);
        UBYTE g = channel_lerp(g0, g1, k, bands - 1);
        UBYTE b = channel_lerp(b0, b1, k, bands - 1);
        add_point(line, ((UWORD)b << 10) | ((UWORD)g << 5) | r);
    }
}

// Rebuilds the colour-change table from all active regions
static void rebuild_gradient(void) {
    UBYTE done[GRADIENT_MAX_REGIONS];
    UBYTE i;

    // Stop the ISR from reading the table while it is rebuilt
    CRITICAL {
        gradient_point_count = 0;
        gradient_point_index = 0;
    }

    build_count = 0;
    for (i = 0; i < GRADIENT_MAX_REGIONS; i++) done[i] = FALSE;

    // Process regions from top to bottom of the screen
    for (;;) {
        BYTE best = -1;
        for (i = 0; i < GRADIENT_MAX_REGIONS; i++) {
            if (done[i] || !gradient_regions[i].active) continue;
            if (best < 0 || gradient_regions[i].start < gradient_regions[(UBYTE)best].start) best = i;
        }
        if (best < 0) break;
        done[(UBYTE)best] = TRUE;

        // Above the first gradient: use its start colour from scanline 0
        if (build_count == 0) {
            gradient_point_lines[0] = 0;
            gradient_point_colors[0] = gradient_regions[(UBYTE)best].from;
            build_count = 1;
        }
        add_region(&gradient_regions[(UBYTE)best]);
    }

    CRITICAL {
        gradient_point_count = build_count;
        gradient_point_index = 0;
        if (gradient_fx_enabled) LYC_REG = GRADIENT_FRAME_START_LYC;
    }
}

/**
    VM_PUSH_CONST slot        (1-based)
    VM_PUSH_CONST start_line
    VM_PUSH_CONST end_line
    VM_PUSH_CONST start_color
    VM_PUSH_CONST end_color
    VM_CALL_NATIVE b_build_gradient, _build_gradient
 */
void build_gradient(SCRIPT_CTX * THIS) OLDCALL BANKED {
    UBYTE slot = (UBYTE)*(int16_t *)VM_REF_TO_PTR(FN_ARG4);
    int16_t start = *(int16_t *)VM_REF_TO_PTR(FN_ARG3);
    int16_t end = *(int16_t *)VM_REF_TO_PTR(FN_ARG2);
    uint16_t start_color = *(uint16_t *)VM_REF_TO_PTR(FN_ARG1);
    uint16_t end_color = *(uint16_t *)VM_REF_TO_PTR(FN_ARG0);

    if (slot < 1 || slot > GRADIENT_MAX_REGIONS) return;

    if (start < 0) start = 0;
    if (end < 0) end = 0;
    if (start > GRADIENT_SCREEN_LINES - 1) start = GRADIENT_SCREEN_LINES - 1;
    if (end > GRADIENT_SCREEN_LINES - 1) end = GRADIENT_SCREEN_LINES - 1;

    // Allow start/end to be given in either order
    if (end < start) {
        int16_t tmp = start;
        start = end;
        end = tmp;
        uint16_t tmp_color = start_color;
        start_color = end_color;
        end_color = tmp_color;
    }

    gradient_region_t * region = &gradient_regions[slot - 1];
    region->start = (UBYTE)start;
    region->end = (UBYTE)end;
    region->from = start_color;
    region->to = end_color;
    region->active = TRUE;

    rebuild_gradient();
}

/**
    VM_PUSH_CONST slot        (1-based, 0 = all)
    VM_CALL_NATIVE b_clear_gradient, _clear_gradient
 */
void clear_gradient(SCRIPT_CTX * THIS) OLDCALL BANKED {
    UBYTE slot = (UBYTE)*(int16_t *)VM_REF_TO_PTR(FN_ARG0);

    if (slot == 0) {
        for (UBYTE i = 0; i < GRADIENT_MAX_REGIONS; i++) gradient_regions[i].active = FALSE;
    } else if (slot <= GRADIENT_MAX_REGIONS) {
        gradient_regions[slot - 1].active = FALSE;
    } else {
        return;
    }

    rebuild_gradient();
}

// VM_CALL_NATIVE b_enable_gradient_fx, _enable_gradient_fx
void enable_gradient_fx(SCRIPT_CTX * THIS) OLDCALL BANKED {
    THIS;

    disable_interrupts();
    CRITICAL {
        remove_LCD(parallax_LCD_isr);
        remove_LCD(fullscreen_LCD_isr);

        remove_LCD(gradient_LCD_isr);
        add_LCD(gradient_LCD_isr);
    }
    gradient_fx_enabled = TRUE;
    gradient_point_index = 0;
    LYC_REG = GRADIENT_FRAME_START_LYC;
    enable_interrupts();
}

// // VM_CALL_NATIVE b_disable_gradient_fx, _disable_gradient_fx
void disable_gradient_fx(SCRIPT_CTX * THIS) OLDCALL BANKED {
    THIS;

    disable_interrupts();

    // restore GBS LCD interrupts
    CRITICAL {
        remove_LCD(gradient_LCD_isr);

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
    }

    gradient_fx_enabled = FALSE;
    LYC_REG = 0u;

    enable_interrupts();
}
