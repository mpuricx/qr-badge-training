/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BATTERY_H_
#define BATTERY_H_

/*
 * Measure the battery voltage.
 *
 * Returns the voltage in millivolts, or a negative errno value.
 */
int battery_read_mv(void);

/* Estimate the charge left in a single LiPo cell, 0 to 100. */
int battery_percent(int millivolts);

#endif /* BATTERY_H_ */
