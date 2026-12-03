/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Battery voltage.
 *
 * The board feeds the battery into a resistor divider that halves the
 * voltage, and reads the result with the ADC. The board devicetree describes
 * all of it in one "voltage-divider" node, and Zephyr's driver for that node
 * turns the divider on, reads the ADC, and scales the value back up. This
 * file only asks for the result, through the sensor API.
 */

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/util.h>

#include "battery.h"

static const struct device *const vbat = DEVICE_DT_GET(DT_ALIAS(vbat));

int battery_read_mv(void)
{
	struct sensor_value voltage;
	int err;

	if (!device_is_ready(vbat)) {
		return -ENODEV;
	}

	err = sensor_sample_fetch(vbat);
	if (err < 0) {
		return err;
	}

	err = sensor_channel_get(vbat, SENSOR_CHAN_VOLTAGE, &voltage);
	if (err < 0) {
		return err;
	}

	return (int)sensor_value_to_milli(&voltage);
}

int battery_percent(int millivolts)
{
	/*
	 * Voltage of a resting LiPo cell against the charge left in it. The
	 * curve is flat in the middle, so a straight line from empty to full
	 * would be far off. Values between two points are interpolated.
	 */
	static const struct {
		int mv;
		int percent;
	} curve[] = {
		{4150, 100}, {4000, 85}, {3850, 60}, {3750, 40},
		{3700, 25},  {3600, 10}, {3450, 3},  {3300, 0},
	};

	if (millivolts >= curve[0].mv) {
		return 100;
	}

	for (size_t i = 1; i < ARRAY_SIZE(curve); i++) {
		if (millivolts >= curve[i].mv) {
			const int span_mv = curve[i - 1].mv - curve[i].mv;
			const int span_percent = curve[i - 1].percent - curve[i].percent;

			return curve[i].percent +
			       (millivolts - curve[i].mv) * span_percent / span_mv;
		}
	}

	return 0;
}
