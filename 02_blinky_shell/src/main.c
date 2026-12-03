/*
 * Copyright (c) 2016 Intel Corporation
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * @zephyr-tutor-meta
 * title: Blink from a thread, inspected and driven from the Zephyr shell
 * board: xiao_ee05/esp32s3/procpu
 * zephyr_version: 4.4.2
 * module: gpio, devicetree, kernel, shell, logging
 * demonstrates: Blink the user LED from a dedicated thread while exposing its state to the Zephyr shell, so the kernel, device and gpio commands can inspect the running system and a custom shell command can drive the LED
 * training_step: 02_blinky_shell
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(training, LOG_LEVEL_INF);

/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)

/*
 * A build error on this line means your board does not provide a "led0"
 * alias. The xiao_ee05 board does: it points at the user LED of the XIAO
 * module.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

/*
 * These are read by the blink thread and written by the shell commands you
 * add in this module, so they are marked volatile.
 */
static volatile bool blink_enabled = true;
static volatile uint32_t blink_period_ms = 500;

static void blink_thread_handler(void *dummy1, void *dummy2, void *dummy3)
{
	ARG_UNUSED(dummy1);
	ARG_UNUSED(dummy2);
	ARG_UNUSED(dummy3);

	if (!device_is_ready(led.port)) {
		LOG_ERR("LED device is not ready");
		return;
	}

	if (gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE) < 0) {
		LOG_ERR("Could not configure the LED pin");
		return;
	}

	while (1) {
		if (blink_enabled) {
			gpio_pin_toggle_dt(&led);
		}
		k_msleep(blink_period_ms);
	}
}

/*
 * 2048 bytes is a comfortable round number, not a measured one. Finding out
 * what this thread actually uses is an exercise in this module.
 */
K_THREAD_DEFINE(blink_thread, 2048,
		blink_thread_handler, NULL, NULL, NULL,
		K_LOWEST_APPLICATION_THREAD_PRIO, 0, 0);

int main(void)
{
	LOG_INF("Blinky and shell app started");

	return 0;
}
