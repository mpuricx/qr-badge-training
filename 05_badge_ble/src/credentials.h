/*
 * Copyright (c) 2025 Golioth, Inc.
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef CREDENTIALS_H_
#define CREDENTIALS_H_

#include <sys/types.h>

#include <psa/crypto.h>
#include <pouch/types.h>

/*
 * Read the device certificate, crt.der, from the credentials directory.
 * The buffer is allocated and stays valid for the life of the firmware.
 *
 * Returns 0, or a negative errno value: -ENOENT if there is no such file.
 */
int credentials_load_certificate(struct pouch_cert *cert);

/*
 * Read the device private key, key.der, and hand it to the PSA crypto
 * library, which is the only place that keeps it from then on.
 *
 * Returns the PSA key identifier, or PSA_KEY_ID_NULL on failure.
 */
psa_key_id_t credentials_load_private_key(void);

/*
 * Read crt.der or key.der into a newly allocated buffer, for the code that
 * needs the raw file. name is the file name inside the credentials
 * directory.
 *
 * Returns the size in bytes, or a negative errno value.
 */
ssize_t credentials_read_file(const char *name, uint8_t **out);

#endif /* CREDENTIALS_H_ */
