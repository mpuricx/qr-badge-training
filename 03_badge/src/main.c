/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * @zephyr-tutor-meta
 * title: Conference badge on ePaper
 * board: xiao_ee05/esp32s3/procpu
 * zephyr_version: 4.4.2
 * module: display, lvgl, input, sensor, adc, poweroff, kconfig, devicetree
 * demonstrates: Show name, title, company and a QR code on an ePaper panel with LVGL, change the page with three keys through the input subsystem, read the battery through a voltage-divider sensor, and spend the rest of the time in deep sleep with the keys as wake-up sources
 * training_step: 03_badge
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "battery.h"
#include "power.h"
#include "ui.h"

LOG_MODULE_REGISTER(badge, LOG_LEVEL_INF);

/*
 * This is the starting point of the exercise: it shows the name page once
 * and then does nothing. In the exercise you make it read the battery,
 * react to the three keys, and sleep between key presses.
 */

static void show(enum ui_page page)
{
	const struct ui_content content = {
		.name = CONFIG_BADGE_NAME,
		.title = CONFIG_BADGE_TITLE,
		.company = CONFIG_BADGE_COMPANY,
		.qr_text = CONFIG_BADGE_QR_TEXT,
		.qr_caption = CONFIG_BADGE_QR_CAPTION,
		/* Step 2: measure the battery here. Negative means unknown. */
		.battery_mv = -1,
		.note = NULL,
	};

	LOG_INF("Showing page %d, battery %d mV", page, content.battery_mv);
	ui_show(page, &content);
}

int main(void)
{
	show(UI_PAGE_NAME);

	/* Step 3: wait for key presses here and show the page they ask for. */

	/* Step 4: go to deep sleep here when the badge runs on battery. */

	return 0;
}
