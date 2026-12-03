/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Deep sleep and wake-up.
 *
 * This is the one file of the badge that is specific to the ESP32-S3: Zephyr
 * provides sys_poweroff() on every SoC, but finding out why the SoC woke up
 * and whether a USB host is present are questions for Espressif's HAL.
 *
 * In deep sleep the SoC keeps only its low-power domain running, and the
 * badge draws microamps. The three keys are described in the board
 * devicetree with the GPIO_INT_WAKEUP flag, which makes the GPIO driver
 * register them as wake-up sources when CONFIG_POWEROFF is enabled. Waking
 * up is a restart: RAM is lost and main() starts again.
 */

#include <esp_sleep.h>
#include <hal/usb_serial_jtag_ll.h>

#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/util.h>

#include "power.h"

LOG_MODULE_REGISTER(power, LOG_LEVEL_INF);

static const struct gpio_dt_spec keys[] = {
	GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(sw1), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(sw2), gpios),
};

/* GPIO number as Espressif counts it: the second port starts at 32. */
static int soc_gpio_number(const struct gpio_dt_spec *spec)
{
	const bool second_port = spec->port == DEVICE_DT_GET(DT_NODELABEL(gpio1));

	return spec->pin + (second_port ? 32 : 0);
}

int power_wake_key(void)
{
	if ((esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_EXT1)) == 0U) {
		return -1;
	}

	const uint64_t pins = esp_sleep_get_ext1_wakeup_status();

	for (size_t i = 0; i < ARRAY_SIZE(keys); i++) {
		if ((pins & BIT64(soc_gpio_number(&keys[i]))) != 0U) {
			return i;
		}
	}

	return -1;
}

bool power_usb_host_connected(void)
{
	/*
	 * A USB host sends a start-of-frame packet every millisecond. Clear
	 * the flag that records one, wait a little, and see if it is back.
	 */
	usb_serial_jtag_ll_clr_intsts_mask(USB_SERIAL_JTAG_INTR_SOF);
	k_msleep(5);

	return (usb_serial_jtag_ll_get_intraw_mask() & USB_SERIAL_JTAG_INTR_SOF) != 0U;
}

void power_off(void)
{
	/*
	 * The keys wake the badge while they are held low. Going to sleep
	 * with a key still pressed would wake it again at once, so wait for
	 * all of them to be released, but not forever.
	 */
	for (int i = 0; i < 50; i++) {
		bool pressed = false;

		for (size_t k = 0; k < ARRAY_SIZE(keys); k++) {
			/* Make sure the pin is an input registered for wake-up. */
			gpio_pin_configure_dt(&keys[k], GPIO_INPUT);
			pressed = pressed || gpio_pin_get_dt(&keys[k]) > 0;
		}
		if (!pressed) {
			break;
		}
		k_msleep(100);
	}

	LOG_INF("Going to deep sleep. Press a key to wake up.");

	/* Let the log reach the console before the SoC stops. */
	while (log_process()) {
	}
	k_msleep(50);

	sys_poweroff();
}
