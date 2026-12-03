/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef DETAILS_H_
#define DETAILS_H_

#include <stddef.h>

/* The texts on the badge that can be changed from the cloud. */
enum details_field {
	DETAILS_NAME,
	DETAILS_TITLE,
	DETAILS_COMPANY,
	DETAILS_FIELD_COUNT,
};

/* Load the stored details. Call once, early in main(). */
void details_init(void);

/*
 * Current value of a field: the one received from the cloud if there is
 * one, otherwise the one from prj.conf.
 */
const char *details_get(enum details_field field);

/* A value of just this character means: use the text from prj.conf. */
#define DETAILS_USE_DEFAULT '-'

/*
 * Change a field and store it, so that it survives deep sleep and power
 * loss. The value does not need to be null terminated. The value "-"
 * removes the stored text and brings back the one from prj.conf.
 *
 * Returns 0, or a negative errno value.
 */
int details_set(enum details_field field, const char *value, size_t len);

#endif /* DETAILS_H_ */
