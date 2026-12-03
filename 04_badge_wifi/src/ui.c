/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * The badge pages, drawn with LVGL.
 *
 * The panel is 800 by 480 pixels and every pixel is either black or white.
 * A page is built from scratch each time it is shown: ePaper keeps the image
 * without power, so nothing has to stay in RAM between two pages.
 */

#include <stdio.h>
#include <string.h>

#include <lvgl.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>
#include <zephyr/version.h>

#include "badge_fonts.h"
#include "battery.h"
#include "ui.h"

LOG_MODULE_REGISTER(ui, LOG_LEVEL_INF);

/* Empty border around every page, in pixels. */
#define MARGIN 24

/* Side of the QR code, in pixels. */
#define QR_SIZE 384

/* Fonts the name is tried in, largest first. */
static const lv_font_t *const name_fonts[] = {
	&badge_font_bold_120,
	&badge_font_bold_88,
	&badge_font_bold_64,
	&badge_font_bold_44,
};

/* Width of the text on one line, in pixels. */
static int32_t text_width(const char *text, const lv_font_t *font)
{
	lv_point_t size;

	lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);

	return size.x;
}

/* Height of the text when wrapped to max_width, in pixels. */
static int32_t text_height(const char *text, const lv_font_t *font, int32_t max_width)
{
	lv_point_t size;

	lv_text_get_size(&size, text, font, 0, 0, max_width, LV_TEXT_FLAG_NONE);

	return size.y;
}

/* True if every single word of the text fits in max_width. */
static bool words_fit(const char *text, const lv_font_t *font, int32_t max_width)
{
	char word[64];

	while (*text != '\0') {
		size_t len = strcspn(text, " ");

		if (len >= sizeof(word)) {
			return false;
		}
		memcpy(word, text, len);
		word[len] = '\0';

		if (text_width(word, font) > max_width) {
			return false;
		}

		text += len;
		text += strspn(text, " ");
	}

	return true;
}

/*
 * Pick the largest font in which the text fits a box of the given size,
 * wrapping at spaces if needed. Falls back to the smallest font.
 */
static const lv_font_t *fit_font(const char *text, int32_t max_width, int32_t max_height)
{
	for (size_t i = 0; i < ARRAY_SIZE(name_fonts); i++) {
		const lv_font_t *font = name_fonts[i];

		if (words_fit(text, font, max_width) &&
		    text_height(text, font, max_width) <= max_height) {
			return font;
		}
	}

	return name_fonts[ARRAY_SIZE(name_fonts) - 1];
}

/* Add a text label to the parent. Long text wraps at the given width. */
static lv_obj_t *add_label(lv_obj_t *parent, const char *text, const lv_font_t *font,
			   int32_t width, lv_text_align_t align)
{
	lv_obj_t *label = lv_label_create(parent);

	lv_obj_set_style_text_font(label, font, 0);
	lv_obj_set_style_text_color(label, lv_color_black(), 0);
	lv_obj_set_style_text_align(label, align, 0);
	lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
	lv_obj_set_width(label, width);
	lv_label_set_text(label, text);

	return label;
}

/* Remove the previous page and return an empty white screen. */
static lv_obj_t *blank_screen(void)
{
	lv_obj_t *screen = lv_screen_active();

	lv_obj_clean(screen);
	lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
	lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

	return screen;
}

/* Battery level in the top right corner, for example "82 %". */
static void add_battery(lv_obj_t *screen, int battery_mv)
{
	char text[16];

	if (battery_mv < 0) {
		return;
	}

	snprintf(text, sizeof(text), "%d %%", battery_percent(battery_mv));

	lv_obj_t *label = add_label(screen, text, &badge_font_regular_26, 160, LV_TEXT_ALIGN_RIGHT);

	lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -MARGIN, MARGIN);
}

static void draw_name_page(lv_obj_t *screen, const struct ui_content *content)
{
	const int32_t width = lv_obj_get_width(screen) - 2 * MARGIN;
	const lv_font_t *name_font = fit_font(content->name, width, 250);

	lv_obj_t *company =
		add_label(screen, content->company, &badge_font_regular_36, width - 180,
			  LV_TEXT_ALIGN_LEFT);
	lv_obj_align(company, LV_ALIGN_TOP_LEFT, MARGIN, MARGIN);

	add_battery(screen, content->battery_mv);

	lv_obj_t *name = add_label(screen, content->name, name_font, width, LV_TEXT_ALIGN_CENTER);
	lv_obj_align(name, LV_ALIGN_CENTER, 0, -10);

	lv_obj_t *title =
		add_label(screen, content->title, &badge_font_bold_44, width, LV_TEXT_ALIGN_CENTER);
	lv_obj_align(title, LV_ALIGN_BOTTOM_MID, 0, -MARGIN - 10);
}

static void draw_qr_page(lv_obj_t *screen, const struct ui_content *content)
{
	const int32_t text_width_px = lv_obj_get_width(screen) - QR_SIZE - 3 * MARGIN;

	lv_obj_t *qr = lv_qrcode_create(screen);

	lv_qrcode_set_size(qr, QR_SIZE);
	lv_qrcode_set_dark_color(qr, lv_color_black());
	lv_qrcode_set_light_color(qr, lv_color_white());
	if (lv_qrcode_update(qr, content->qr_text, strlen(content->qr_text)) != LV_RESULT_OK) {
		LOG_ERR("The QR text is too long to encode");
	}
	lv_obj_align(qr, LV_ALIGN_LEFT_MID, MARGIN, 0);

	lv_obj_t *name = add_label(screen, content->name,
				   fit_font(content->name, text_width_px, 250), text_width_px,
				   LV_TEXT_ALIGN_LEFT);
	lv_obj_align(name, LV_ALIGN_TOP_LEFT, QR_SIZE + 2 * MARGIN, 48);

	lv_obj_t *caption = add_label(screen, content->qr_caption, &badge_font_regular_36,
				      text_width_px, LV_TEXT_ALIGN_LEFT);
	lv_obj_align(caption, LV_ALIGN_BOTTOM_LEFT, QR_SIZE + 2 * MARGIN, -48);
}

static void draw_status_page(lv_obj_t *screen, const struct ui_content *content)
{
	const int32_t width = lv_obj_get_width(screen) - 2 * MARGIN;
	char text[256];
	int len = 0;

	lv_obj_t *heading =
		add_label(screen, "Badge status", &badge_font_bold_64, width, LV_TEXT_ALIGN_LEFT);
	lv_obj_align(heading, LV_ALIGN_TOP_LEFT, MARGIN, MARGIN);

	if (content->battery_mv >= 0) {
		len += snprintf(text + len, sizeof(text) - len, "Battery: %d.%02d V (%d %%)\n",
				content->battery_mv / 1000, (content->battery_mv % 1000) / 10,
				battery_percent(content->battery_mv));
	} else {
		len += snprintf(text + len, sizeof(text) - len, "Battery: unknown\n");
	}
	len += snprintf(text + len, sizeof(text) - len, "Zephyr: %s\n", KERNEL_VERSION_STRING);
	if (content->note != NULL) {
		len += snprintf(text + len, sizeof(text) - len, "%s\n", content->note);
	}

	lv_obj_t *details =
		add_label(screen, text, &badge_font_regular_36, width, LV_TEXT_ALIGN_LEFT);
	lv_obj_align(details, LV_ALIGN_TOP_LEFT, MARGIN, 140);

	lv_obj_t *keys = add_label(screen, "KEY1 name   KEY2 QR code   KEY3 sync and status",
				   &badge_font_regular_26, width, LV_TEXT_ALIGN_LEFT);
	lv_obj_align(keys, LV_ALIGN_BOTTOM_LEFT, MARGIN, -MARGIN);
}

void ui_show(enum ui_page page, const struct ui_content *content)
{
	lv_obj_t *screen = blank_screen();

	switch (page) {
	case UI_PAGE_QR:
		draw_qr_page(screen, content);
		break;
	case UI_PAGE_STATUS:
		draw_status_page(screen, content);
		break;
	case UI_PAGE_NAME:
	default:
		draw_name_page(screen, content);
		break;
	}

	/*
	 * Render now, in this thread. LVGL hands the image to the display
	 * driver in strips; the driver starts the refresh after the last one
	 * and returns when the panel has finished.
	 */
	lv_refr_now(NULL);
}
