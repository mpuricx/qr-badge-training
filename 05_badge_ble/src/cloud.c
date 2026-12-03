/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * The badge's side of the conversation with Golioth, using Pouch.
 *
 * Pouch packs everything the device wants to say into one encrypted
 * container, the pouch, and unpacks the one that comes back. This file
 * decides what goes in and what to do with what comes out:
 *
 *   uplink    the battery level, to Golioth's Stream service
 *   downlink  name, title and company, from Golioth's Settings service
 *
 * How the pouch travels is not decided here. See transport.h.
 */

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <golioth/settings_callbacks.h>
#include <pouch/pouch.h>
#include <pouch/uplink.h>

#include "battery.h"
#include "cloud.h"
#include "credentials.h"
#include "details.h"
#include "transport.h"

LOG_MODULE_REGISTER(cloud, LOG_LEVEL_INF);

/*
 * Uplink: Pouch calls this each time it starts to fill a pouch. Every entry
 * written here is sent to Golioth in the next exchange.
 *
 * A path that starts with ".s/" goes to the Stream service, which keeps a
 * time series: one record per sync, visible in the Golioth console.
 */
static void report_battery(void)
{
	char json[48];
	const int mv = battery_read_mv();

	if (mv < 0) {
		return;
	}

	const int len = snprintf(json, sizeof(json), "{\"mv\":%d,\"percent\":%d}", mv,
				 battery_percent(mv));

	pouch_uplink_entry_write(".s/battery", POUCH_CONTENT_TYPE_JSON, json, len, POUCH_FOREVER);
}

POUCH_UPLINK_HANDLER(report_battery);

/*
 * Downlink: Golioth's Settings service sends the settings defined for this
 * device in the Golioth console. Each handler below is called when its
 * setting arrives, with the new value.
 */
static int on_name_setting(const char *value, size_t len)
{
	return details_set(DETAILS_NAME, value, len);
}

static int on_title_setting(const char *value, size_t len)
{
	return details_set(DETAILS_TITLE, value, len);
}

static int on_company_setting(const char *value, size_t len)
{
	return details_set(DETAILS_COMPANY, value, len);
}

GOLIOTH_SETTINGS_HANDLER(NAME, on_name_setting);
GOLIOTH_SETTINGS_HANDLER(TITLE, on_title_setting);
GOLIOTH_SETTINGS_HANDLER(COMPANY, on_company_setting);

/* Give Pouch the identity of this badge. Needed once after each start. */
static int start_pouch(void)
{
	static bool started;
	struct pouch_config config = {0};
	int err;

	if (started) {
		return 0;
	}

	err = credentials_load_certificate(&config.certificate);
	if (err < 0) {
		LOG_ERR("No device certificate (%d)", err);
		return -EACCES;
	}

	config.private_key = credentials_load_private_key();
	if (config.private_key == PSA_KEY_ID_NULL) {
		LOG_ERR("No device private key");
		return -EACCES;
	}

	err = pouch_init(&config);
	if (err != 0) {
		LOG_ERR("Pouch did not start (%d)", err);
		return err;
	}

	started = true;

	return 0;
}

int cloud_sync(char *note, size_t note_len)
{
	int err = start_pouch();

	if (err == -EACCES) {
		snprintf(note, note_len, "Cloud: no certificate or key on the badge");
		return err;
	}
	if (err == 0) {
		LOG_INF("Syncing over %s", transport_name());
		err = transport_sync();
	}

	switch (err) {
	case 0:
		snprintf(note, note_len, "Cloud: synced over %s", transport_name());
		break;
	case -ENOENT:
		snprintf(note, note_len, "Cloud: %s is not set up", transport_name());
		break;
	case -ETIMEDOUT:
	case -EAGAIN:
		snprintf(note, note_len, "Cloud: no answer over %s", transport_name());
		break;
	case -ENOSYS:
		snprintf(note, note_len, "Cloud: %s sync is not written yet", transport_name());
		break;
	default:
		snprintf(note, note_len, "Cloud: sync over %s failed (%d)", transport_name(), err);
		break;
	}

	LOG_INF("%s", note);

	return err;
}
