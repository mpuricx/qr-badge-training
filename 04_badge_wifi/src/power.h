/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef POWER_H_
#define POWER_H_

#include <stdbool.h>

/*
 * Which key woke the badge from deep sleep: 0 for KEY1, 1 for KEY2, 2 for
 * KEY3. Returns -1 if the badge started for another reason, such as power
 * on, the RESET button, or flashing.
 */
int power_wake_key(void);

/*
 * True if the USB port is connected to a computer. A charger or a power
 * bank does not count: they supply power but do not talk USB.
 */
bool power_usb_host_connected(void);

/*
 * Enter deep sleep. Does not return: pressing a key restarts the badge,
 * and main() runs again from the top.
 */
void power_off(void);

#endif /* POWER_H_ */
