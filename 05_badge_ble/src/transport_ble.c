/*
 * Copyright (c) 2026 Golioth, Inc.
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Transport for exercise 5: the badge has no network of its own. It
 * advertises over Bluetooth Low Energy that it has a pouch to exchange, a
 * gateway in range connects to it, and the gateway carries the pouch to
 * Golioth and back.
 *
 * Adapted from the Bluetooth code of Pouch's Zephyr BLE GATT example. The
 * gateway cannot read the pouch: it is encrypted between the badge and
 * Golioth with the same certificate and key that exercise 4 used.
 */

#include <errno.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>

#include <pouch/events.h>
#include <pouch/pouch.h>
#include <pouch/transport/bluetooth/gatt.h>

#include "transport.h"

LOG_MODULE_REGISTER(transport_ble, LOG_LEVEL_INF);

#define SYNC_TIMEOUT K_SECONDS(CONFIG_BADGE_SYNC_TIMEOUT_S)

/*
 * What the badge advertises: the Pouch service, with a flag that tells
 * gateways whether the badge wants to sync right now, and a name.
 */
static struct pouch_gatt_adv service_data = POUCH_GATT_ADV_DATA_INIT;

static const struct bt_data advertisement[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA(BT_DATA_SVC_DATA16, &service_data, sizeof(service_data)),
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

static struct bt_conn *gateway;
static K_SEM_DEFINE(session_done, 0, 1);
static K_SEM_DEFINE(gateway_gone, 0, 1);

const char *transport_name(void)
{
	return "Bluetooth";
}

static void on_connected(struct bt_conn *conn, uint8_t err)
{
	if (err != 0U) {
		LOG_WRN("A gateway failed to connect (0x%02x)", err);
		return;
	}

	LOG_INF("A gateway connected");
	gateway = bt_conn_ref(conn);
}

static void on_disconnected(struct bt_conn *conn, uint8_t reason)
{
	LOG_INF("The gateway disconnected (0x%02x)", reason);

	if (gateway != NULL) {
		bt_conn_unref(gateway);
		gateway = NULL;
	}
	k_sem_give(&gateway_gone);
}

BT_CONN_CB_DEFINE(connection_callbacks) = {
	.connected = on_connected,
	.disconnected = on_disconnected,
};

/*
 * Step 2 of the exercise: Pouch reports when an exchange starts and when it
 * is complete. Add a handler for those events here, registered with
 * POUCH_EVENT_HANDLER(), that gives the session_done semaphore when the
 * event is POUCH_EVENT_SESSION_END.
 */

static int start_bluetooth(void)
{
	static bool started;
	int err;

	if (started) {
		return 0;
	}

	err = bt_enable(NULL);
	if (err != 0) {
		LOG_ERR("Bluetooth did not start (%d)", err);
		return err;
	}

	/*
	 * Load the pairing with the gateway that was stored the last time.
	 * The badge restarts on every wake-up, and without this it would be
	 * a stranger to the gateway each time.
	 */
	settings_load_subtree("bt");

	started = true;

	return 0;
}

int transport_sync(void)
{
	int err = start_bluetooth();

	if (err != 0) {
		return err;
	}

	k_sem_reset(&session_done);
	k_sem_reset(&gateway_gone);

	/* Advertise, with the "please sync with me" flag set. */
	pouch_gatt_adv_req_sync(&service_data, true);
	err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_2, advertisement, ARRAY_SIZE(advertisement),
			      NULL, 0);
	if (err != 0) {
		LOG_ERR("Could not start advertising (%d)", err);
		return err;
	}

	LOG_INF("Advertising, waiting for a gateway");

	/*
	 * Step 3 of the exercise: write the rest of this function.
	 *
	 * 1. Wait for session_done, for at most SYNC_TIMEOUT.
	 * 2. Stop advertising with bt_le_adv_stop().
	 * 3. If the exchange completed, give the gateway up to 3 seconds to
	 *    disconnect by itself: wait for gateway_gone.
	 * 4. If the gateway is still connected after that, disconnect it
	 *    with bt_conn_disconnect().
	 *
	 * Return 0 if the exchange completed and -ETIMEDOUT if it did not.
	 */

	(void)bt_le_adv_stop();

	return -ENOSYS;
}
