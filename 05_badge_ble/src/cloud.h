/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef CLOUD_H_
#define CLOUD_H_

#include <stddef.h>

/*
 * Exchange data with Golioth once: send what the badge has to report and
 * receive what the cloud has for the badge. Blocks until the exchange is
 * over or has failed.
 *
 * A one-line result, fit for the status page, is written to note.
 *
 * Returns 0, or a negative errno value.
 */
int cloud_sync(char *note, size_t note_len);

#endif /* CLOUD_H_ */
