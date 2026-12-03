/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * @zephyr-tutor-meta
 * title: Conference badge connected to Golioth over WiFi with Pouch
 * board: xiao_ee05/esp32s3/procpu
 * zephyr_version: 4.4.2
 * module: pouch, golioth, wifi, networking, tls, settings, littlefs, mcumgr, display, lvgl, poweroff
 * demonstrates: Sync an ePaper conference badge with Golioth using Pouch over the HTTP transport on WiFi: report the battery level to the Stream service and receive name, title and company from the Settings service, with per-device certificates stored in LittleFS
 * training_step: 04_badge_wifi
 */

#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "battery.h"
#include "cloud.h"
#include "details.h"
#include "power.h"
#include "ui.h"

LOG_MODULE_REGISTER(badge, LOG_LEVEL_INF);

/* Pages asked for by key presses, waiting to be shown by main(). */
K_MSGQ_DEFINE(page_requests, sizeof(enum ui_page), 4, 1);

/* KEY1, KEY2 and KEY3 each show one page. */
static const enum ui_page key_pages[] = {UI_PAGE_NAME, UI_PAGE_QR, UI_PAGE_STATUS};

/*
 * Called by the input subsystem for every key event, in the input thread.
 * Drawing takes seconds, so the handler only leaves a note for main().
 */
static void on_key(struct input_event *event, void *user_data)
{
	enum ui_page page;

	ARG_UNUSED(user_data);

	if (event->type != INPUT_EV_KEY || event->value == 0) {
		return; /* not a key, or a key release */
	}

	switch (event->code) {
	case INPUT_KEY_1:
		page = UI_PAGE_NAME;
		break;
	case INPUT_KEY_2:
		page = UI_PAGE_QR;
		break;
	case INPUT_KEY_3:
		page = UI_PAGE_STATUS;
		break;
	default:
		return;
	}

	(void)k_msgq_put(&page_requests, &page, K_NO_WAIT);
}

INPUT_CALLBACK_DEFINE(NULL, on_key, NULL);

static void show(enum ui_page page)
{
	char note[64] = "";

	/*
	 * KEY3 does two things: it syncs with the cloud, then shows the
	 * status page with the result. Syncing first means that a new name
	 * is already known when the page is drawn.
	 */
	if (page == UI_PAGE_STATUS) {
		(void)cloud_sync(note, sizeof(note));
	}

	const struct ui_content content = {
		.name = details_get(DETAILS_NAME),
		.title = details_get(DETAILS_TITLE),
		.company = details_get(DETAILS_COMPANY),
		.qr_text = CONFIG_BADGE_QR_TEXT,
		.qr_caption = CONFIG_BADGE_QR_CAPTION,
		.battery_mv = battery_read_mv(),
		.note = note[0] != '\0' ? note : NULL,
	};

	LOG_INF("Showing page %d, battery %d mV", page, content.battery_mv);
	ui_show(page, &content);
}

int main(void)
{
	/*
	 * If a key woke the badge, show that key's page. After power on or
	 * RESET, show the name.
	 */
	const int wake_key = power_wake_key();
	enum ui_page page = wake_key >= 0 ? key_pages[wake_key] : UI_PAGE_NAME;

	/* Name, title and company may have been changed from the cloud. */
	details_init();

	while (true) {
		show(page);

		/*
		 * The page is on the panel and stays there without power.
		 *
		 * On battery there is nothing left to do: sleep until a key
		 * is pressed. Connected to a computer, stay awake instead,
		 * so that the shell, flashing and the keys keep working.
		 */
		while (k_msgq_get(&page_requests, &page, K_SECONDS(1)) != 0) {
			if (!power_usb_host_connected()) {
				power_off();
			}
		}
	}

	return 0;
}
