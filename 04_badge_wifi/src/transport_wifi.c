/*
 * Copyright (c) 2026 Golioth, Inc.
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Transport for exercise 4: the badge joins a WiFi network and talks to
 * Golioth's gateway itself, over HTTPS.
 *
 * Adapted from the WiFi code of Pouch's Zephyr HTTP client example. The
 * WiFi network name and password are not compiled in. They are stored on
 * the badge from the shell:
 *
 *   uart:~$ wifi cred add -s <network> -p <password> -k 1
 */

#include <errno.h>
#include <stdlib.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/tls_credentials.h>
#include <zephyr/net/wifi_credentials.h>
#include <zephyr/net/wifi_mgmt.h>

#include <pouch/transport/http/client.h>

#include "credentials.h"
#include "transport.h"

LOG_MODULE_REGISTER(transport_wifi, LOG_LEVEL_INF);

#define SEC_TAG      CONFIG_BADGE_TLS_SEC_TAG
#define STEP_TIMEOUT K_SECONDS(CONFIG_BADGE_SYNC_TIMEOUT_S)

/* The certificate authority that signed the gateway's certificate. */
static const uint8_t gateway_ca[] = {
#include "gateway-ca.inc"
};

static K_SEM_DEFINE(wifi_connected, 0, 1);
static struct net_mgmt_event_callback wifi_events;

const char *transport_name(void)
{
	return "WiFi";
}

static void on_wifi_event(struct net_mgmt_event_callback *cb, uint64_t event, struct net_if *iface)
{
	ARG_UNUSED(iface);

	if (event != NET_EVENT_WIFI_CONNECT_RESULT) {
		return;
	}

	const struct wifi_status *status = cb->info;

	if (status->status != 0) {
		LOG_ERR("Could not join the WiFi network (status %d)", status->status);
	} else {
		LOG_INF("Joined the WiFi network");
		k_sem_give(&wifi_connected);
	}
}

/* Called for every stored network: ask the WiFi driver to join it. */
static void join_network(void *cb_arg, const char *ssid, size_t ssid_len)
{
	struct net_if *iface = cb_arg;
	struct wifi_credentials_personal creds = {0};

	if (wifi_credentials_get_by_ssid_personal_struct(ssid, ssid_len, &creds) != 0) {
		return;
	}

	struct wifi_connect_req_params params = {
		.ssid = creds.header.ssid,
		.ssid_length = creds.header.ssid_len,
		.psk = creds.password,
		.psk_length = creds.password_len,
		.security = creds.header.type,
		.channel = WIFI_CHANNEL_ANY,
		.band = WIFI_FREQ_BAND_UNKNOWN,
		.mfp = WIFI_MFP_OPTIONAL,
	};

	LOG_INF("Joining \"%.*s\"", (int)ssid_len, ssid);
	net_mgmt(NET_REQUEST_WIFI_CONNECT, iface, &params, sizeof(params));
}

static int wifi_connect(void)
{
	if (wifi_credentials_is_empty()) {
		LOG_ERR("No WiFi network stored. Add one with: wifi cred add -s <network> "
			"-p <password> -k 1");
		return -ENOENT;
	}

	net_mgmt_init_event_callback(&wifi_events, on_wifi_event, NET_EVENT_WIFI_CONNECT_RESULT);
	net_mgmt_add_event_callback(&wifi_events);

	wifi_credentials_for_each_ssid(join_network, net_if_get_wifi_sta());

	if (k_sem_take(&wifi_connected, STEP_TIMEOUT) != 0) {
		LOG_ERR("Timed out joining the WiFi network");
		return -ETIMEDOUT;
	}

	return 0;
}

/*
 * The gateway and the badge authenticate each other (mutual TLS). Zephyr's
 * TLS sockets take the certificates from a credential store, by tag.
 */
static int add_tls_credentials(void)
{
	uint8_t *crt;
	uint8_t *key;
	ssize_t crt_len;
	ssize_t key_len;
	int err;

	crt_len = credentials_read_file("crt.der", &crt);
	if (crt_len < 0) {
		return (int)crt_len;
	}

	key_len = credentials_read_file("key.der", &key);
	if (key_len < 0) {
		free(crt);
		return (int)key_len;
	}

	/* The store keeps pointers, so the buffers are never freed. */
	err = tls_credential_add(SEC_TAG, TLS_CREDENTIAL_CA_CERTIFICATE, gateway_ca,
				 sizeof(gateway_ca));
	if (err == 0) {
		err = tls_credential_add(SEC_TAG, TLS_CREDENTIAL_PUBLIC_CERTIFICATE, crt, crt_len);
	}
	if (err == 0) {
		err = tls_credential_add(SEC_TAG, TLS_CREDENTIAL_PRIVATE_KEY, key, key_len);
	}

	return err;
}

int transport_sync(void)
{
	static bool ready;
	int err;

	if (!ready) {
		err = add_tls_credentials();
		if (err < 0) {
			LOG_ERR("Could not set up the TLS credentials (%d)", err);
			return err;
		}

		err = wifi_connect();
		if (err < 0) {
			return err;
		}

		/* Waits until the network has given the badge an address. */
		err = pouch_http_client_init(SEC_TAG, STEP_TIMEOUT);
		if (err != 0) {
			LOG_ERR("Could not start the HTTP transport (%d)", err);
			return err < 0 ? err : -EIO;
		}

		ready = true;
	}

	/* Send the uplink pouch and fetch the downlink pouch. */
	err = pouch_http_client_sync(STEP_TIMEOUT);
	if (err != 0) {
		return err < 0 ? err : -EIO;
	}

	return 0;
}
