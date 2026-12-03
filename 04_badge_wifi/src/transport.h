/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef TRANSPORT_H_
#define TRANSPORT_H_

/*
 * The way a pouch travels between the badge and Golioth. cloud.c does not
 * know or care which one is compiled in: exercise 4 uses WiFi, exercise 5
 * replaces it with Bluetooth and a gateway, and cloud.c stays the same.
 */

/* Short name for the status page, for example "WiFi". */
const char *transport_name(void);

/*
 * Carry one exchange: deliver the uplink and fetch the downlink. Blocks
 * until done. Pouch must be initialised first.
 *
 * Returns 0, or a negative errno value.
 */
int transport_sync(void);

#endif /* TRANSPORT_H_ */
