/*
 * Copyright (c) 2012-2014 Wind River Systems, Inc.
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * @zephyr-tutor-meta
 * title: Hello World
 * board: xiao_ee05/esp32s3/procpu
 * zephyr_version: 4.4.2
 * module: kernel, printk, console
 * demonstrates: Minimal Zephyr application that prints "Hello World" with the board target over the console using printk, repeated every two seconds so that the message is still there when the USB console is opened
 * training_step: 01_helloworld
 */

#include <zephyr/kernel.h>

int main(void)
{
	/*
	 * The console of this board is the USB port of the SoC itself. A
	 * message printed once at boot is gone before you can open the
	 * port, so say hello again every two seconds.
	 */
	while (1) {
		printk("Hello World! %s\n", CONFIG_BOARD_TARGET);
		k_msleep(2000);
	}

	return 0;
}
