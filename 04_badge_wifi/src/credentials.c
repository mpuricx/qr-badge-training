/*
 * Copyright (c) 2025 Golioth, Inc.
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * The device certificate and private key.
 *
 * Adapted from the credentials code of Pouch's Zephyr examples. Each badge
 * has its own pair, stored as two files on the LittleFS file system:
 *
 *   /lfs1/credentials/crt.der   certificate, tells Golioth who the badge is
 *   /lfs1/credentials/key.der   private key, proves it
 *
 * They are uploaded over USB after flashing and are not part of the
 * firmware image, so the same firmware runs on every badge and no secret
 * is ever compiled in or committed.
 */

#include <errno.h>
#include <stdlib.h>

#include <mbedtls/pk.h>
#include <mbedtls/psa_util.h>
#include <zephyr/fs/fs.h>
#include <zephyr/logging/log.h>

#include "credentials.h"

LOG_MODULE_REGISTER(credentials, LOG_LEVEL_INF);

#define CREDENTIALS_DIR CONFIG_BADGE_CREDENTIALS_DIR

/* Create the directory on first boot, so that the upload has a target. */
static void ensure_credentials_dir(void)
{
	struct fs_dirent entry;
	int err = fs_stat(CREDENTIALS_DIR, &entry);

	if (err == -ENOENT) {
		err = fs_mkdir(CREDENTIALS_DIR);
	}
	if (err < 0) {
		LOG_ERR("Could not create %s (%d)", CREDENTIALS_DIR, err);
	}
}

ssize_t credentials_read_file(const char *name, uint8_t **out)
{
	char path[64];
	struct fs_dirent entry;
	struct fs_file_t file;
	uint8_t *buf;
	ssize_t size;
	int err;

	ensure_credentials_dir();

	snprintk(path, sizeof(path), "%s/%s", CREDENTIALS_DIR, name);

	err = fs_stat(path, &entry);
	if (err < 0) {
		return err;
	}
	if (entry.type != FS_DIR_ENTRY_FILE || entry.size == 0) {
		return -ENOENT;
	}

	buf = malloc(entry.size);
	if (buf == NULL) {
		return -ENOMEM;
	}

	fs_file_t_init(&file);
	err = fs_open(&file, path, FS_O_READ);
	if (err < 0) {
		LOG_ERR("Could not open %s (%d)", path, err);
		free(buf);
		return err;
	}

	size = fs_read(&file, buf, entry.size);
	fs_close(&file);
	if (size < 0) {
		LOG_ERR("Could not read %s (%d)", path, (int)size);
		free(buf);
		return size;
	}

	*out = buf;

	return size;
}

int credentials_load_certificate(struct pouch_cert *cert)
{
	uint8_t *buf;
	ssize_t size = credentials_read_file("crt.der", &buf);

	if (size < 0) {
		return (int)size;
	}

	cert->buffer = buf;
	cert->size = size;

	return 0;
}

psa_key_id_t credentials_load_private_key(void)
{
	psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
	psa_key_id_t key_id = PSA_KEY_ID_NULL;
	mbedtls_pk_context pk;
	uint8_t *buf;
	ssize_t size;
	int err;

	size = credentials_read_file("key.der", &buf);
	if (size < 0) {
		return PSA_KEY_ID_NULL;
	}

	mbedtls_pk_init(&pk);
	err = mbedtls_pk_parse_key(&pk, buf, size, NULL, 0);
	free(buf);
	if (err != 0) {
		LOG_ERR("Could not parse the private key (-0x%x)", -err);
		return PSA_KEY_ID_NULL;
	}

	/* Pouch uses the key to agree on a session key with Golioth. */
	psa_set_key_algorithm(&attributes, PSA_ALG_ECDH);
	psa_set_key_type(&attributes, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
	psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_DERIVE);

	err = mbedtls_pk_import_into_psa(&pk, &attributes, &key_id);
	mbedtls_pk_free(&pk);
	if (err != 0) {
		LOG_ERR("Could not import the private key (-0x%x)", -err);
		return PSA_KEY_ID_NULL;
	}

	return key_id;
}
