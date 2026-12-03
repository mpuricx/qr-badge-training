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
 * Uplink, step 3 of the exercise: report the battery level.
 *
 * Write a function that takes no arguments and returns nothing, and
 * register it with POUCH_UPLINK_HANDLER(). Pouch calls it each time it
 * starts to fill a pouch. In it, write one entry with
 * pouch_uplink_entry_write() to the path ".s/battery".
 */

/*
 * Downlink, step 4 of the exercise: receive name, title and company.
 *
 * Write one handler per setting, of the form
 *
 *   static int on_name_setting(const char *value, size_t len)
 *
 * that passes the value on to details_set(), and register each with
 * GOLIOTH_SETTINGS_HANDLER(), using the keys NAME, TITLE and COMPANY.
 */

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
