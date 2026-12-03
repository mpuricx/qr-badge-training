/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BADGE_FONTS_H_
#define BADGE_FONTS_H_

#include <lvgl.h>

/*
 * The Ubuntu font, rendered at fixed sizes as 1 bit per pixel bitmaps by
 * tools/gen_fonts.py. The number is the size in pixels. Each font covers
 * ASCII, Latin-1 Supplement and Latin Extended-A (U+0020 to U+017F).
 */
extern const lv_font_t badge_font_bold_120;
extern const lv_font_t badge_font_bold_88;
extern const lv_font_t badge_font_bold_64;
extern const lv_font_t badge_font_bold_44;
extern const lv_font_t badge_font_regular_36;
extern const lv_font_t badge_font_regular_26;

#endif /* BADGE_FONTS_H_ */
