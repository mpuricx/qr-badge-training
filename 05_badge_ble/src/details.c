/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Who the badge belongs to.
 *
 * The values start as the CONFIG_BADGE_* options from prj.conf. A value
 * received from the cloud replaces them and is saved with Zephyr's settings
 * subsystem, under the keys "badge/name", "badge/title" and "badge/company".
 * The settings are kept in a file on the LittleFS file system, so a new
 * name is still there after deep sleep, a reset, or a flat battery.
 */

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/util.h>

#include "details.h"

LOG_MODULE_REGISTER(details, LOG_LEVEL_INF);

#define MAX_LEN 96

static const char *const keys[DETAILS_FIELD_COUNT] = {
	[DETAILS_NAME] = "name",
	[DETAILS_TITLE] = "title",
	[DETAILS_COMPANY] = "company",
};

/* The values from prj.conf, used until the cloud says otherwise. */
static const char *const defaults[DETAILS_FIELD_COUNT] = {
	[DETAILS_NAME] = CONFIG_BADGE_NAME,
	[DETAILS_TITLE] = CONFIG_BADGE_TITLE,
	[DETAILS_COMPANY] = CONFIG_BADGE_COMPANY,
};

static char values[DETAILS_FIELD_COUNT][MAX_LEN] = {
	[DETAILS_NAME] = CONFIG_BADGE_NAME,
	[DETAILS_TITLE] = CONFIG_BADGE_TITLE,
	[DETAILS_COMPANY] = CONFIG_BADGE_COMPANY,
};

/* Called by the settings subsystem for every stored "badge/..." entry. */
static int on_setting_loaded(const char *key, size_t len, settings_read_cb read_cb, void *cb_arg)
{
	for (int field = 0; field < DETAILS_FIELD_COUNT; field++) {
		if (strcmp(key, keys[field]) == 0) {
			char value[MAX_LEN] = {0};
			ssize_t read = read_cb(cb_arg, value, sizeof(value) - 1);

			if (read < 0) {
				return (int)read;
			}

			memcpy(values[field], value, sizeof(value));
			return 0;
		}
	}

	return -ENOENT;
}

SETTINGS_STATIC_HANDLER_DEFINE(badge, "badge", NULL, on_setting_loaded, NULL, NULL);

void details_init(void)
{
	int err = settings_subsys_init();

	if (err == 0) {
		err = settings_load();
	}
	if (err < 0) {
		LOG_WRN("Could not load stored settings (%d), using the defaults", err);
	}
}

const char *details_get(enum details_field field)
{
	return values[field];
}

int details_set(enum details_field field, const char *value, size_t len)
{
	char path[32];
	int err;

	if (field >= DETAILS_FIELD_COUNT) {
		return -EINVAL;
	}
	if (len == 0 || len >= MAX_LEN) {
		return -EINVAL;
	}

	/*
	 * A single dash means "no value from the cloud": go back to the
	 * text from prj.conf. The training project uses it as the value
	 * for every badge that has no setting of its own.
	 */
	if (len == 1 && value[0] == DETAILS_USE_DEFAULT) {
		if (strcmp(values[field], defaults[field]) == 0) {
			return 0;
		}

		strncpy(values[field], defaults[field], MAX_LEN - 1);
		values[field][MAX_LEN - 1] = '\0';
		snprintf(path, sizeof(path), "badge/%s", keys[field]);
		LOG_INF("%s is back to \"%s\"", path, values[field]);

		return settings_delete(path);
	}
	if (strlen(values[field]) == len && memcmp(values[field], value, len) == 0) {
		return 0; /* unchanged: do not wear the flash */
	}

	memset(values[field], 0, MAX_LEN);
	memcpy(values[field], value, len);

	snprintf(path, sizeof(path), "badge/%s", keys[field]);
	err = settings_save_one(path, values[field], len);
	if (err < 0) {
		LOG_ERR("Could not store %s (%d)", path, err);
		return err;
	}

	LOG_INF("%s is now \"%s\"", path, values[field]);

	return 0;
}
