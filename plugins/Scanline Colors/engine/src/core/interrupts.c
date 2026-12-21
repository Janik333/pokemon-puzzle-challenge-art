#pragma bank 255

/*
    Replaces GB Studio 4.3's src/core/interrupts.c (engine 4.3.0-e1, gbvm
    commit bd6f41cc). It is GB Studio's file with three changes for
    Scanline Colors, each marked "Scanline Colors":

    - remove_LCD_ISRs (run on every scene change and game reset/load) also
      removes the Scanline Colors interrupt, so the effect is off in the
      next scene until Enable Scanline Colors runs again.
    - simple_LCD_isr and fullscreen_LCD_isr do nothing while the effect is
      on, because Scanline Colors needs the LYC register to itself. While
      it is on, the window/dialogue cut-off and Logo scene splits don't run.
      When it is off they behave exactly like GB Studio's own.

    GB Studio is MIT licensed, Copyright (c) Chris Maltby.
*/

#include <gbdk/platform.h>

#include "interrupts.h"

#include "scroll.h"
#include "parallax.h"
#include "ui.h"

#include "scanline_colors.h"    // Scanline Colors

#define LYC_SYNC_VALUE 150u

UBYTE hide_sprites;                                // default initialized to FALSE
UBYTE show_actors_on_overlay;                      // default initialized to FALSE
UBYTE overlay_cut_scanline = LYC_SYNC_VALUE;

void remove_LCD_ISRs(void) BANKED {
    CRITICAL {
        remove_LCD(parallax_LCD_isr);
        remove_LCD(simple_LCD_isr);
        remove_LCD(fullscreen_LCD_isr);
        // Scanline Colors: turn the effect off on scene change
        remove_LCD(slc_LCD_isr);
        slc_enabled = FALSE;
        LCDC_REG &= ~LCDCF_BG8000;
    }
}

void simple_LCD_isr(void) NONBANKED {
    // Scanline Colors: keep scrolling working, leave LYC to the effect
    if (slc_enabled) {
        SCX_REG = draw_scroll_x;
        SCY_REG = draw_scroll_y;
        return;
    }
    if (LYC_REG == LYC_SYNC_VALUE) {
        SCX_REG = draw_scroll_x;
        SCY_REG = draw_scroll_y;
        if (WY_REG) {
            if (WY_REG < MENU_CLOSED_Y) LYC_REG = WY_REG - 1;
        } else {
            if ((WX_REG == DEVICE_WINDOW_PX_OFFSET_X) && (show_actors_on_overlay == FALSE)) HIDE_SPRITES;
            LYC_REG = overlay_cut_scanline;
        }
    } else {
        if (LYC_REG < overlay_cut_scanline) {
            if ((WX_REG == DEVICE_WINDOW_PX_OFFSET_X) && (show_actors_on_overlay == FALSE)) {
                while (STAT_REG & STATF_BUSY) ;
                HIDE_SPRITES;
            }
            LYC_REG = overlay_cut_scanline;
        } else {
            while (STAT_REG & STATF_BUSY) ;
            WX_REG = 0, HIDE_WIN;
            if (!hide_sprites) SHOW_SPRITES;
            LYC_REG = LYC_SYNC_VALUE;
            return;
        }
    }
}

void fullscreen_LCD_isr(void) NONBANKED {
    // Scanline Colors: leave LYC to the effect
    if (slc_enabled) return;
    if (LYC_REG == LYC_SYNC_VALUE) {
        LCDC_REG &= ~LCDCF_BG8000;
        SCX_REG = draw_scroll_x;
        SCY_REG = draw_scroll_y;
        LYC_REG = (9 * 8) - 1;
    } else {
        while (STAT_REG & STATF_BUSY) ;
        LCDC_REG |= LCDCF_BG8000;
        LYC_REG = LYC_SYNC_VALUE;
    }
}

void VBL_isr(void) NONBANKED {
    if ((WY_REG = win_pos_y) < MENU_CLOSED_Y) WX_REG = (win_pos_x + DEVICE_WINDOW_PX_OFFSET_X), SHOW_WIN; else WX_REG = 0, HIDE_WIN;
    if (hide_sprites) HIDE_SPRITES; else SHOW_SPRITES;
    scroll_shadow_update();
}
