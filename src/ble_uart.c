#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/fs/fs.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/util.h>

#include <bluetooth/gatt_dm.h>
#include <bluetooth/services/nus.h>
#include <bluetooth/services/nus_client.h>

#include "ble_uart.h"

LOG_MODULE_REGISTER(ble_uart, CONFIG_LOG_DEFAULT_LEVEL);

#define DEVICE_NAME CONFIG_BT_DEVICE_NAME
#define DEVICE_NAME_LEN (sizeof(DEVICE_NAME) - 1)
#define BLE_UART_AUTOCONNECT_PATH "/nand/config/bt_conn.conf"
#define BLE_UART_AUTOCONNECT_TEMP_PATH "/nand/config/bt_conn.tmp"
#define BLE_UART_AUTOCONNECT_LINE_MAX 96

static const struct bt_data advertising_data[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA_BYTES(BT_DATA_UUID128_ALL, BT_UUID_NUS_VAL),
};

static const struct bt_data scan_response_data[] = {
	BT_DATA(BT_DATA_NAME_COMPLETE, DEVICE_NAME, DEVICE_NAME_LEN),
};

struct central_peer {
	struct bt_conn *conn;
	struct bt_nus_client nus;
	struct ble_uart_device device;
	bool used;
	bool connecting;
	bool link_connected;
	bool nus_ready;
};

struct peripheral_peer {
	struct bt_conn *conn;
	struct ble_uart_device device;
	bool used;
};

static struct ble_uart_callbacks app_callbacks;
static struct k_spinlock callback_lock;
static struct k_spinlock peers_lock;
static struct k_spinlock saved_lock;
static K_MUTEX_DEFINE(connect_mutex);
static K_MUTEX_DEFINE(storage_mutex);

static struct central_peer central_peers[BLE_UART_MAX_CENTRAL_PEERS];
static struct peripheral_peer peripheral_peers[BLE_UART_MAX_PERIPHERAL_PEERS];
static struct ble_uart_device saved_peers[BLE_UART_MAX_CENTRAL_PEERS];
static size_t saved_peer_count;
static struct ble_uart_device auto_connect_candidate;
static bool auto_connect_pending;

static atomic_t init_attempted;
static atomic_t initialized;
static atomic_t requested_roles;
static atomic_t central_connecting;
static atomic_t scan_active;
static atomic_t advertising_active;

static const uint8_t nus_uuid_bytes[] = {BT_UUID_NUS_VAL};

static void roles_work_handler(struct k_work *work);
static void auto_connect_work_handler(struct k_work *work);
static void central_peer_release(struct central_peer *peer);
static int nus_client_callbacks_init(struct central_peer *peer);
static struct peripheral_peer *peripheral_peer_find_locked(
	struct bt_conn *conn);
static K_WORK_DEFINE(roles_work, roles_work_handler);
static K_WORK_DEFINE(auto_connect_work, auto_connect_work_handler);

static void scan_received(const struct bt_le_scan_recv_info *info,
			  struct net_buf_simple *ad);
static struct bt_le_scan_cb scan_callbacks = {
	.recv = scan_received,
};

static struct bt_conn *connection_ref(struct bt_conn *conn)
{
	return conn ? bt_conn_ref(conn) : NULL;
}

static void notify_role_error(enum ble_uart_role role, int err)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.role_error) {
		callbacks.role_error(role, err);
	}
}

static void notify_connection_changed(enum ble_uart_role role, bool connected)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.connection_changed) {
		callbacks.connection_changed(role, connected);
	}
}

static void notify_peer_connection_changed(const struct ble_uart_device *device,
					  bool connected)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.peer_connection_changed) {
		callbacks.peer_connection_changed(device, connected);
	}
}

static void notify_data_received(enum ble_uart_role role, const uint8_t *data,
				 uint16_t len)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.data_received) {
		callbacks.data_received(role, data, len);
	}
}

static void notify_peer_data_received(const struct ble_uart_device *device,
				      const uint8_t *data, uint16_t len)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.peer_data_received) {
		callbacks.peer_data_received(device, data, len);
	}
	if (callbacks.data_received) {
		callbacks.data_received(device->role, data, len);
	}
}

static void notify_send_complete(enum ble_uart_role role, int err)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.send_complete) {
		callbacks.send_complete(role, err);
	}
}

static void notify_peer_send_complete(const struct ble_uart_device *device,
				      int err)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.peer_send_complete) {
		callbacks.peer_send_complete(device, err);
	}
	if (callbacks.send_complete) {
		callbacks.send_complete(device->role, err);
	}
}

static void notify_device_found(const struct ble_uart_device *device)
{
	struct ble_uart_callbacks callbacks;
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	callbacks = app_callbacks;
	k_spin_unlock(&callback_lock, key);

	if (callbacks.device_found) {
		callbacks.device_found(device);
	}
}

static bool any_central_peer_ready(void)
{
	bool ready = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		ready |= central_peers[i].nus_ready;
	}

	k_spin_unlock(&peers_lock, key);
	return ready;
}

static bool any_peripheral_peer_connected(void)
{
	bool connected = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	for (size_t i = 0; i < ARRAY_SIZE(peripheral_peers); i++) {
		connected |= peripheral_peers[i].used;
	}

	k_spin_unlock(&peers_lock, key);
	return connected;
}

static size_t peripheral_peer_count(void)
{
	size_t count = 0;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	for (size_t i = 0; i < ARRAY_SIZE(peripheral_peers); i++) {
		count += peripheral_peers[i].used;
	}

	k_spin_unlock(&peers_lock, key);
	return count;
}

static bool central_address_in_use_locked(const bt_addr_le_t *address)
{
	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		if (central_peers[i].used &&
		    bt_addr_le_cmp(&central_peers[i].device.address, address) == 0) {
			return true;
		}
	}
	return false;
}

static bool address_is_autoconnect_peer(const bt_addr_le_t *address)
{
	bool found = false;
	k_spinlock_key_t key = k_spin_lock(&saved_lock);

	for (size_t i = 0; i < saved_peer_count; i++) {
		if (bt_addr_le_cmp(&saved_peers[i].address, address) == 0) {
			found = true;
			break;
		}
	}

	k_spin_unlock(&saved_lock, key);
	return found;
}

static size_t saved_peers_snapshot(struct ble_uart_device *devices,
				   size_t capacity)
{
	size_t count;
	size_t copy_count;
	k_spinlock_key_t key = k_spin_lock(&saved_lock);

	count = saved_peer_count;
	copy_count = MIN(count, capacity);
	if (devices && copy_count != 0) {
		memcpy(devices, saved_peers,
		       copy_count * sizeof(saved_peers[0]));
	}

	k_spin_unlock(&saved_lock, key);
	return count;
}

static int persist_saved_peers(const struct ble_uart_device *devices,
			       size_t count)
{
	struct fs_file_t file;
	char line[BLE_UART_AUTOCONNECT_LINE_MAX];
	ssize_t written;
	int err;

	fs_file_t_init(&file);
	err = fs_open(&file, BLE_UART_AUTOCONNECT_TEMP_PATH,
		      FS_O_CREATE | FS_O_WRITE | FS_O_TRUNC);
	if (err != 0) {
		LOG_ERR("Cannot open %s: %d", BLE_UART_AUTOCONNECT_TEMP_PATH, err);
		return err;
	}

	for (size_t i = 0; i < count; i++) {
		const bt_addr_le_t *addr = &devices[i].address;
		const char *name = devices[i].name;
		size_t name_len = strnlen(name, sizeof(devices[i].name));

		/* Формат строки: байты адреса в отображаемом порядке, тип адреса, имя. */
		int len = snprintk(line, sizeof(line),
				   "%02X:%02X:%02X:%02X:%02X:%02X %u ",
				   addr->a.val[5], addr->a.val[4], addr->a.val[3],
				   addr->a.val[2], addr->a.val[1], addr->a.val[0],
				   addr->type);
		if (len < 0 || (size_t)len >= sizeof(line)) {
			err = -EINVAL;
			goto close_file;
		}

		for (size_t j = 0; j < name_len && (size_t)len < sizeof(line) - 2;
		     j++) {
			char ch = name[j];

			line[len++] = (ch == '\r' || ch == '\n' || ch == '|') ?
				      '_' : ch;
		}
		line[len++] = '\n';

		written = fs_write(&file, line, len);
		if (written != len) {
			err = written < 0 ? (int)written : -EIO;
			LOG_ERR("Cannot write %s: %d", BLE_UART_AUTOCONNECT_TEMP_PATH,
				err);
			goto close_file;
		}
	}

	err = fs_sync(&file);
	if (err != 0) {
		LOG_ERR("Cannot sync %s: %d", BLE_UART_AUTOCONNECT_TEMP_PATH, err);
	}

close_file:
	{
		int close_err = fs_close(&file);

		if (err == 0 && close_err != 0) {
			err = close_err;
			LOG_ERR("Cannot close %s: %d", BLE_UART_AUTOCONNECT_TEMP_PATH,
				err);
		}
	}

	if (err == 0) {
		err = fs_rename(BLE_UART_AUTOCONNECT_TEMP_PATH,
				BLE_UART_AUTOCONNECT_PATH);
		if (err != 0) {
			LOG_ERR("Cannot replace %s: %d", BLE_UART_AUTOCONNECT_PATH,
				err);
		}
	}

	return err;
}

static int load_saved_peers(void)
{
	struct fs_dirent entry;
	struct fs_file_t file;
	struct ble_uart_device loaded[BLE_UART_MAX_CENTRAL_PEERS] = {0};
	char line[BLE_UART_AUTOCONNECT_LINE_MAX];
	size_t line_len = 0;
	size_t loaded_count = 0;
	int err;

	err = fs_stat("/nand/config", &entry);
	if (err == -ENOENT) {
		err = fs_mkdir("/nand/config");
		if (err != 0 && err != -EEXIST) {
			LOG_ERR("Cannot create /nand/config: %d", err);
			return err;
		}
	} else if (err != 0) {
		LOG_ERR("Cannot access /nand/config: %d", err);
		return err;
	} else if (entry.type != FS_DIR_ENTRY_DIR) {
		LOG_ERR("/nand/config is not a directory");
		return -ENOTDIR;
	}

	fs_file_t_init(&file);
	err = fs_open(&file, BLE_UART_AUTOCONNECT_PATH, FS_O_READ);
	if (err == -ENOENT) {
		return persist_saved_peers(NULL, 0);
	}
	if (err != 0) {
		LOG_ERR("Cannot open %s: %d", BLE_UART_AUTOCONNECT_PATH, err);
		return err;
	}

	while (loaded_count < ARRAY_SIZE(loaded)) {
		char ch;
		ssize_t read_count = fs_read(&file, &ch, 1);

		if (read_count < 0) {
			err = (int)read_count;
			LOG_ERR("Cannot read %s: %d", BLE_UART_AUTOCONNECT_PATH,
				err);
			goto close_file;
		}
		if (read_count == 0) {
			break;
		}
		if (ch != '\n' && line_len < sizeof(line) - 1) {
			line[line_len++] = ch;
			continue;
		}
		if (ch != '\n') {
			while (ch != '\n') {
				read_count = fs_read(&file, &ch, 1);
				if (read_count <= 0) {
					break;
				}
			}
			LOG_WRN("Ignoring overlong Bluetooth peer entry");
		} else if (line_len != 0) {
			unsigned int b[6];
			unsigned int type;
			char name[BLE_UART_DEVICE_NAME_MAX] = {0};
			int fields;

			line[line_len] = '\0';
			fields = sscanf(line,
					"%2x:%2x:%2x:%2x:%2x:%2x %u %31[^\r\n]",
					&b[0], &b[1], &b[2], &b[3], &b[4], &b[5],
					&type, name);
			if (fields < 7 || type > UINT8_MAX ||
			    b[0] > UINT8_MAX || b[1] > UINT8_MAX ||
			    b[2] > UINT8_MAX || b[3] > UINT8_MAX ||
			    b[4] > UINT8_MAX || b[5] > UINT8_MAX) {
				LOG_WRN("Ignoring malformed Bluetooth peer entry");
			} else {
				struct ble_uart_device *device =
					&loaded[loaded_count];

				device->address.type = (uint8_t)type;
				device->address.a.val[5] = (uint8_t)b[0];
				device->address.a.val[4] = (uint8_t)b[1];
				device->address.a.val[3] = (uint8_t)b[2];
				device->address.a.val[2] = (uint8_t)b[3];
				device->address.a.val[1] = (uint8_t)b[4];
				device->address.a.val[0] = (uint8_t)b[5];
				device->role = BLE_UART_ROLE_CENTRAL;
				device->connectable = true;
				device->auto_connect = true;
				strncpy(device->name, name,
					sizeof(device->name) - 1);
				if (!bt_addr_le_is_identity(&device->address)) {
					LOG_WRN("Ignoring non-identity saved BLE address");
				} else {
					loaded_count++;
				}
			}
			line_len = 0;
		} else {
			line_len = 0;
		}
	}

	if (line_len != 0) {
		LOG_WRN("Ignoring incomplete final Bluetooth peer entry");
	}

	err = 0;

close_file:
	{
		int close_err = fs_close(&file);

		if (err == 0 && close_err != 0) {
			err = close_err;
			LOG_ERR("Cannot close %s: %d", BLE_UART_AUTOCONNECT_PATH,
				err);
		}
	}
	if (err != 0) {
		return err;
	}

	k_spinlock_key_t key = k_spin_lock(&saved_lock);
	memcpy(saved_peers, loaded, loaded_count * sizeof(loaded[0]));
	saved_peer_count = loaded_count;
	k_spin_unlock(&saved_lock, key);

	LOG_INF("Loaded %u Bluetooth auto-connect peers", (unsigned int)loaded_count);
	return 0;
}

static int add_saved_peer_internal(const struct ble_uart_device *device)
{
	struct ble_uart_device snapshot[BLE_UART_MAX_CENTRAL_PEERS];
	size_t count;
	bool found = false;
	int err;

	k_mutex_lock(&storage_mutex, K_FOREVER);
	k_spinlock_key_t key = k_spin_lock(&saved_lock);
	for (size_t i = 0; i < saved_peer_count; i++) {
		if (bt_addr_le_cmp(&saved_peers[i].address, &device->address) == 0) {
			if (device->name[0] != '\0') {
				strncpy(saved_peers[i].name, device->name,
					sizeof(saved_peers[i].name) - 1);
			}
			found = true;
			break;
		}
	}

	if (!found && saved_peer_count == ARRAY_SIZE(saved_peers)) {
		k_spin_unlock(&saved_lock, key);
		k_mutex_unlock(&storage_mutex);
		return -ENOMEM;
	}

	if (!found) {
		saved_peers[saved_peer_count] = *device;
		saved_peers[saved_peer_count].role = BLE_UART_ROLE_CENTRAL;
		saved_peers[saved_peer_count].auto_connect = true;
		saved_peers[saved_peer_count].connected = false;
		saved_peer_count++;
	}
	count = saved_peer_count;
	memcpy(snapshot, saved_peers, count * sizeof(snapshot[0]));
	k_spin_unlock(&saved_lock, key);

	err = persist_saved_peers(snapshot, count);
	if (err != 0) {
		(void)load_saved_peers();
	}
	k_mutex_unlock(&storage_mutex);
	return err;
}

static void nus_server_received(struct bt_conn *conn, const uint8_t *data,
			       uint16_t len)
{
	struct ble_uart_device device;
	bool found = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	struct peripheral_peer *peer = peripheral_peer_find_locked(conn);
	if (peer) {
		device = peer->device;
		found = true;
	}
	k_spin_unlock(&peers_lock, key);

	if (found) {
		notify_peer_data_received(&device, data, len);
	} else {
		notify_data_received(BLE_UART_ROLE_PERIPHERAL, data, len);
	}
}

static void nus_server_sent(struct bt_conn *conn)
{
	struct ble_uart_device device;
	bool found = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	struct peripheral_peer *peer = peripheral_peer_find_locked(conn);
	if (peer) {
		device = peer->device;
		found = true;
	}
	k_spin_unlock(&peers_lock, key);

	if (found) {
		notify_peer_send_complete(&device, 0);
	} else {
		notify_send_complete(BLE_UART_ROLE_PERIPHERAL, 0);
	}
}

static void nus_server_send_enabled(enum bt_nus_send_status status)
{
	ARG_UNUSED(status);
}

static struct bt_nus_cb nus_server_callbacks = {
	.received = nus_server_received,
	.sent = nus_server_sent,
	.send_enabled = nus_server_send_enabled,
};

static struct central_peer *central_peer_for_nus(struct bt_nus_client *nus)
{
	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		if (&central_peers[i].nus == nus) {
			return &central_peers[i];
		}
	}
	return NULL;
}

static uint8_t nus_client_received(struct bt_nus_client *nus,
				   const uint8_t *data, uint16_t len)
{
	struct central_peer *peer = central_peer_for_nus(nus);
	struct ble_uart_device device;
	bool found = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	if (peer && peer->used && peer->nus_ready) {
		device = peer->device;
		found = true;
	}
	k_spin_unlock(&peers_lock, key);

	if (found) {
		notify_peer_data_received(&device, data, len);
	} else {
		notify_data_received(BLE_UART_ROLE_CENTRAL, data, len);
	}
	return BT_GATT_ITER_CONTINUE;
}

static void nus_client_sent(struct bt_nus_client *nus, uint8_t err,
			    const uint8_t *data, uint16_t len)
{
	ARG_UNUSED(data);
	ARG_UNUSED(len);

	struct central_peer *peer = central_peer_for_nus(nus);
	struct ble_uart_device device;
	bool found = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	if (peer && peer->used) {
		device = peer->device;
		found = true;
	}
	k_spin_unlock(&peers_lock, key);

	if (found) {
		notify_peer_send_complete(&device, err);
	} else {
		notify_send_complete(BLE_UART_ROLE_CENTRAL, err);
	}
}

static void nus_client_unsubscribed(struct bt_nus_client *nus)
{
	struct central_peer *peer = central_peer_for_nus(nus);
	struct ble_uart_device device;
	bool notify = false;

	if (!peer) {
		return;
	}

	k_spinlock_key_t key = k_spin_lock(&peers_lock);
	if (peer->used && peer->nus_ready) {
		peer->nus_ready = false;
		peer->device.connected = false;
		device = peer->device;
		notify = true;
	}
	k_spin_unlock(&peers_lock, key);

	if (notify) {
		notify_peer_connection_changed(&device, false);
		if (!any_central_peer_ready()) {
			notify_connection_changed(BLE_UART_ROLE_CENTRAL, false);
		}
	}
}

static void discovery_complete(struct bt_gatt_dm *dm, void *context)
{
	struct central_peer *peer = context;
	struct bt_conn *conn = bt_gatt_dm_conn_get(dm);
	struct ble_uart_device device;
	int err;

	err = bt_nus_handles_assign(dm, &peer->nus);
	if (err == 0) {
		err = bt_nus_subscribe_receive(&peer->nus);
	}

	bt_gatt_dm_data_release(dm);
	if (err != 0) {
		LOG_ERR("NUS client setup failed: %d", err);
		notify_role_error(BLE_UART_ROLE_CENTRAL, err);
		(void)bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
		return;
	}

	k_spinlock_key_t key = k_spin_lock(&peers_lock);
	if (!peer->used ||
	    !(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
		k_spin_unlock(&peers_lock, key);
		(void)bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
		return;
	}
	peer->nus_ready = true;
	peer->device.connected = true;
	device = peer->device;
	k_spin_unlock(&peers_lock, key);

	notify_peer_connection_changed(&device, true);
	notify_connection_changed(BLE_UART_ROLE_CENTRAL, true);
	(void)k_work_submit(&roles_work);
}

static void discovery_service_not_found(struct bt_conn *conn, void *context)
{
	ARG_UNUSED(context);

	LOG_WRN("Connected device does not expose Nordic UART Service");
	notify_role_error(BLE_UART_ROLE_CENTRAL, -ENOTSUP);
	(void)bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
}

static void discovery_error(struct bt_conn *conn, int err, void *context)
{
	ARG_UNUSED(context);

	LOG_ERR("NUS service discovery failed: %d", err);
	notify_role_error(BLE_UART_ROLE_CENTRAL, err);
	(void)bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
}

static const struct bt_gatt_dm_cb discovery_callbacks = {
	.completed = discovery_complete,
	.service_not_found = discovery_service_not_found,
	.error_found = discovery_error,
};

static void start_nus_discovery(struct central_peer *peer)
{
	int err = bt_gatt_dm_start(peer->conn, BT_UUID_NUS_SERVICE,
				   &discovery_callbacks, peer);

	if (err != 0) {
		LOG_ERR("Could not start NUS discovery: %d", err);
		notify_role_error(BLE_UART_ROLE_CENTRAL, err);
		(void)bt_conn_disconnect(peer->conn,
					 BT_HCI_ERR_REMOTE_USER_TERM_CONN);
	}
}

struct scan_parse_context {
	struct ble_uart_device *device;
};

static bool scan_parse_advertisement(struct bt_data *data, void *user_data)
{
	struct scan_parse_context *context = user_data;
	struct ble_uart_device *device = context->device;

	if (data->type == BT_DATA_NAME_COMPLETE ||
	    data->type == BT_DATA_NAME_SHORTENED) {
		size_t name_len = MIN(data->data_len, sizeof(device->name) - 1);

		memcpy(device->name, data->data, name_len);
		device->name[name_len] = '\0';
	} else if (data->type == BT_DATA_UUID128_ALL ||
		   data->type == BT_DATA_UUID128_SOME) {
		for (size_t offset = 0;
		     offset + sizeof(nus_uuid_bytes) <= data->data_len;
		     offset += sizeof(nus_uuid_bytes)) {
			if (memcmp(&data->data[offset], nus_uuid_bytes,
				   sizeof(nus_uuid_bytes)) == 0) {
				device->has_nus = true;
				break;
			}
		}
	}

	return true;
}

static bool queue_auto_connect(const struct ble_uart_device *device)
{
	bool queued = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	if (!central_address_in_use_locked(&device->address) &&
	    !auto_connect_pending) {
		auto_connect_candidate = *device;
		auto_connect_pending = true;
		queued = true;
	}

	k_spin_unlock(&peers_lock, key);

	if (queued) {
		(void)k_work_submit(&auto_connect_work);
	}
	return queued;
}

static void scan_received(const struct bt_le_scan_recv_info *info,
			  struct net_buf_simple *ad)
{
	struct ble_uart_device device = {0};
	struct scan_parse_context context = {
		.device = &device,
	};

	if (!info->addr || !atomic_get(&scan_active) ||
	    !(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
		return;
	}

	bt_addr_le_copy(&device.address, info->addr);
	device.role = BLE_UART_ROLE_CENTRAL;
	device.rssi = info->rssi;
	device.connectable =
		(info->adv_props & BT_GAP_ADV_PROP_CONNECTABLE) != 0;
	bt_data_parse(ad, scan_parse_advertisement, &context);

	if (device.connectable &&
	    address_is_autoconnect_peer(&device.address)) {
		(void)queue_auto_connect(&device);
	}

	notify_device_found(&device);
}

static struct central_peer *central_peer_find_locked(struct bt_conn *conn)
{
	const bt_addr_le_t *address = bt_conn_get_dst(conn);

	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		struct central_peer *peer = &central_peers[i];

		if (peer->used &&
		    (peer->conn == conn ||
		     (address && peer->connecting &&
		      bt_addr_le_cmp(&peer->device.address, address) == 0))) {
			if (!peer->conn) {
				peer->conn = bt_conn_ref(conn);
			}
			return peer;
		}
	}
	return NULL;
}

static struct peripheral_peer *peripheral_peer_find_locked(struct bt_conn *conn)
{
	for (size_t i = 0; i < ARRAY_SIZE(peripheral_peers); i++) {
		if (peripheral_peers[i].used && peripheral_peers[i].conn == conn) {
			return &peripheral_peers[i];
		}
	}
	return NULL;
}

static struct peripheral_peer *peripheral_peer_reserve_locked(
	struct bt_conn *conn)
{
	for (size_t i = 0; i < ARRAY_SIZE(peripheral_peers); i++) {
		if (!peripheral_peers[i].used) {
			struct peripheral_peer *peer = &peripheral_peers[i];

			memset(peer, 0, sizeof(*peer));
			peer->used = true;
			peer->conn = bt_conn_ref(conn);
			peer->device.role = BLE_UART_ROLE_PERIPHERAL;
			peer->device.connected = true;
			bt_addr_le_copy(&peer->device.address, bt_conn_get_dst(conn));
			return peer;
		}
	}
	return NULL;
}

static void connected(struct bt_conn *conn, uint8_t conn_err)
{
	struct bt_conn_info info;
	struct central_peer *central_peer;
	struct peripheral_peer *peripheral_peer = NULL;
	struct ble_uart_device device;
	int err = bt_conn_get_info(conn, &info);

	if (err != 0 || info.type != BT_CONN_TYPE_LE) {
		LOG_ERR("Unable to identify Bluetooth connection: %d", err);
		return;
	}

	if (info.role == BT_CONN_ROLE_CENTRAL) {
		k_spinlock_key_t key = k_spin_lock(&peers_lock);
		central_peer = central_peer_find_locked(conn);
		atomic_clear(&central_connecting);
		if (central_peer && conn_err == 0) {
			central_peer->connecting = false;
			central_peer->link_connected = true;
			bt_addr_le_copy(&central_peer->device.address,
					bt_conn_get_dst(conn));
		}
		k_spin_unlock(&peers_lock, key);

		if (!central_peer) {
			LOG_WRN("Connection from untracked central peer");
			return;
		}

		if (conn_err != 0) {
			LOG_WRN("Central connection failed: 0x%02x", conn_err);
			central_peer_release(central_peer);
			notify_role_error(BLE_UART_ROLE_CENTRAL, -ECONNREFUSED);
			(void)k_work_submit(&roles_work);
			return;
		}

		if (!(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
			(void)bt_conn_disconnect(conn,
						 BT_HCI_ERR_REMOTE_USER_TERM_CONN);
			return;
		}

		start_nus_discovery(central_peer);
		return;
	}

	k_spinlock_key_t key = k_spin_lock(&peers_lock);
	if (conn_err == 0) {
		peripheral_peer = peripheral_peer_reserve_locked(conn);
		if (peripheral_peer) {
			device = peripheral_peer->device;
			atomic_clear(&advertising_active);
		}
	}
	k_spin_unlock(&peers_lock, key);

	if (conn_err != 0) {
		LOG_WRN("Peripheral connection failed: 0x%02x", conn_err);
		return;
	}
	if (!peripheral_peer) {
		LOG_WRN("Peripheral connection limit reached");
		(void)bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
		notify_role_error(BLE_UART_ROLE_PERIPHERAL, -ENOMEM);
		return;
	}
	if (!(atomic_get(&requested_roles) & BLE_UART_ROLE_PERIPHERAL)) {
		(void)bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
		return;
	}

	notify_peer_connection_changed(&device, true);
	notify_connection_changed(BLE_UART_ROLE_PERIPHERAL, true);
	(void)k_work_submit(&roles_work);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
	struct central_peer *central_peer;
	struct peripheral_peer *peripheral_peer;
	struct ble_uart_device device;
	bool notify = false;
	bool central = false;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	central_peer = central_peer_find_locked(conn);
	if (central_peer) {
		device = central_peer->device;
		device.connected = central_peer->nus_ready;
		central_peer->conn = NULL;
		central_peer->connecting = false;
		central_peer->link_connected = false;
		central_peer->nus_ready = false;
		central_peer->used = false;
		central_peer->nus.conn = NULL;
		atomic_set(&central_peer->nus.state, 0);
		atomic_clear(&central_connecting);
		notify = device.connected;
		central = true;
	}

	peripheral_peer = peripheral_peer_find_locked(conn);
	if (peripheral_peer) {
		device = peripheral_peer->device;
		peripheral_peer->conn = NULL;
		memset(peripheral_peer, 0, sizeof(*peripheral_peer));
		notify = true;
	}
	k_spin_unlock(&peers_lock, key);

	if (central_peer || peripheral_peer) {
		bt_conn_unref(conn);
	}
	LOG_INF("Bluetooth disconnected (reason 0x%02x)", reason);

	if (notify) {
		notify_peer_connection_changed(&device, false);
		if (central) {
			if (!any_central_peer_ready()) {
				notify_connection_changed(BLE_UART_ROLE_CENTRAL,
							  false);
			}
		} else if (!any_peripheral_peer_connected()) {
			notify_connection_changed(BLE_UART_ROLE_PERIPHERAL,
						  false);
		}
	}
	(void)k_work_submit(&roles_work);
}

BT_CONN_CB_DEFINE(connection_callbacks) = {
	.connected = connected,
	.disconnected = disconnected,
};

static struct central_peer *central_peer_reserve(
	const struct ble_uart_device *device)
{
	struct central_peer *peer = NULL;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	if (central_address_in_use_locked(&device->address)) {
		k_spin_unlock(&peers_lock, key);
		return NULL;
	}

	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		if (!central_peers[i].used) {
			peer = &central_peers[i];
			peer->used = true;
			peer->connecting = true;
			peer->device = *device;
			peer->device.role = BLE_UART_ROLE_CENTRAL;
			peer->device.connected = false;
			peer->device.auto_connect = true;
			break;
		}
	}

	k_spin_unlock(&peers_lock, key);

	if (peer) {
		int err = nus_client_callbacks_init(peer);

		if (err != 0) {
			LOG_ERR("NUS client initialization failed: %d", err);
			central_peer_release(peer);
			notify_role_error(BLE_UART_ROLE_CENTRAL, err);
			return NULL;
		}
	}
	return peer;
}

static void central_peer_release(struct central_peer *peer)
{
	struct bt_conn *conn;
	k_spinlock_key_t key = k_spin_lock(&peers_lock);

	conn = peer->conn;
	memset(&peer->device, 0, sizeof(peer->device));
	peer->conn = NULL;
	peer->used = false;
	peer->connecting = false;
	peer->link_connected = false;
	peer->nus_ready = false;
	peer->nus.conn = NULL;
	atomic_set(&peer->nus.state, 0);
	k_spin_unlock(&peers_lock, key);

	if (conn) {
		bt_conn_unref(conn);
	}
}

static int start_central_connection(const struct ble_uart_device *device)
{
	struct central_peer *peer;
	struct bt_conn *conn = NULL;
	int err;

	if (!(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
		return -EACCES;
	}
	if (!atomic_cas(&central_connecting, 0, 1)) {
		return -EBUSY;
	}

	err = bt_le_scan_stop();
	if (err != 0 && err != -EALREADY) {
		atomic_clear(&central_connecting);
		LOG_ERR("Could not stop scanning before connecting: %d", err);
		return err;
	}
	atomic_clear(&scan_active);

	peer = central_peer_reserve(device);
	if (!peer) {
		atomic_clear(&central_connecting);
		return -ENOMEM;
	}

	err = bt_conn_le_create(&device->address, BT_CONN_LE_CREATE_CONN,
				BT_LE_CONN_PARAM_DEFAULT, &conn);
	if (err != 0) {
		atomic_clear(&central_connecting);
		LOG_ERR("Could not connect to selected BLE device: %d", err);
		central_peer_release(peer);
		notify_role_error(BLE_UART_ROLE_CENTRAL, err);
		(void)k_work_submit(&roles_work);
		return err;
	}

	k_spinlock_key_t key = k_spin_lock(&peers_lock);
	if (peer->used && !peer->conn) {
		peer->conn = conn;
		conn = NULL;
	}
	k_spin_unlock(&peers_lock, key);
	if (conn) {
		bt_conn_unref(conn);
	}
	return 0;
}

static void auto_connect_work_handler(struct k_work *work)
{
	struct ble_uart_device device;
	bool pending;
	k_spinlock_key_t key;
	int err;

	ARG_UNUSED(work);
	k_mutex_lock(&connect_mutex, K_FOREVER);

	key = k_spin_lock(&peers_lock);
	pending = auto_connect_pending;
	device = auto_connect_candidate;
	auto_connect_pending = false;
	k_spin_unlock(&peers_lock, key);

	if (!pending || !(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
		k_mutex_unlock(&connect_mutex);
		return;
	}

	err = start_central_connection(&device);
	if (err != 0 && err != -ENOMEM) {
		LOG_WRN("Auto-connect to saved peer failed: %d", err);
	}
	k_mutex_unlock(&connect_mutex);
}

static void roles_work_handler(struct k_work *work)
{
	uint8_t roles = (uint8_t)atomic_get(&requested_roles);
	struct bt_conn *disconnect_list[CONFIG_BT_MAX_CONN];
	enum ble_uart_role disconnect_roles[CONFIG_BT_MAX_CONN];
	size_t disconnect_count = 0;
	int err;

	ARG_UNUSED(work);

	if ((roles & BLE_UART_ROLE_PERIPHERAL) &&
	    !atomic_get(&advertising_active) &&
	    peripheral_peer_count() < ARRAY_SIZE(peripheral_peers)) {
		err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, advertising_data,
				      ARRAY_SIZE(advertising_data),
				      scan_response_data,
				      ARRAY_SIZE(scan_response_data));
		if (err == 0) {
			atomic_set(&advertising_active, 1);
			LOG_INF("NUS peripheral advertising started");
		} else if (err != -EALREADY) {
			LOG_ERR("Could not start advertising: %d", err);
			notify_role_error(BLE_UART_ROLE_PERIPHERAL, err);
		}
	} else if (!(roles & BLE_UART_ROLE_PERIPHERAL) &&
		   atomic_cas(&advertising_active, 1, 0)) {
		err = bt_le_adv_stop();
		if (err != 0 && err != -EALREADY) {
			LOG_ERR("Could not stop advertising: %d", err);
			notify_role_error(BLE_UART_ROLE_PERIPHERAL, err);
		}
	}

	if ((roles & BLE_UART_ROLE_CENTRAL) &&
	    !atomic_get(&scan_active) &&
	    !atomic_get(&central_connecting)) {
		err = bt_le_scan_start(BT_LE_SCAN_ACTIVE, NULL);
		if (err == 0 || err == -EALREADY) {
			atomic_set(&scan_active, 1);
			LOG_INF("NUS central scanning started");
		} else {
			LOG_ERR("Could not start central scan: %d", err);
			notify_role_error(BLE_UART_ROLE_CENTRAL, err);
		}
	} else if (!(roles & BLE_UART_ROLE_CENTRAL) &&
		   atomic_cas(&scan_active, 1, 0)) {
		err = bt_le_scan_stop();
		if (err != 0 && err != -EALREADY) {
			LOG_ERR("Could not stop central scan: %d", err);
			notify_role_error(BLE_UART_ROLE_CENTRAL, err);
		}
	}

	k_mutex_lock(&connect_mutex, K_FOREVER);
	k_spinlock_key_t key = k_spin_lock(&peers_lock);
	if (!(roles & BLE_UART_ROLE_CENTRAL)) {
		for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
			if (!central_peers[i].used || !central_peers[i].conn) {
				continue;
			}
			disconnect_list[disconnect_count++] =
				bt_conn_ref(central_peers[i].conn);
			disconnect_roles[disconnect_count - 1] =
				BLE_UART_ROLE_CENTRAL;
		}
	}
	if (!(roles & BLE_UART_ROLE_PERIPHERAL)) {
		for (size_t i = 0; i < ARRAY_SIZE(peripheral_peers); i++) {
			if (!peripheral_peers[i].used || !peripheral_peers[i].conn) {
				continue;
			}
			disconnect_list[disconnect_count] =
				bt_conn_ref(peripheral_peers[i].conn);
			disconnect_roles[disconnect_count++] =
				BLE_UART_ROLE_PERIPHERAL;
		}
	}
	k_spin_unlock(&peers_lock, key);
	k_mutex_unlock(&connect_mutex);

	for (size_t i = 0; i < disconnect_count; i++) {
		err = bt_conn_disconnect(disconnect_list[i],
					 BT_HCI_ERR_REMOTE_USER_TERM_CONN);
		if (err != 0 && err != -EALREADY && err != -ENOTCONN) {
			notify_role_error(disconnect_roles[i], err);
		}
		bt_conn_unref(disconnect_list[i]);
	}
}

static int nus_client_callbacks_init(struct central_peer *peer)
{
	struct bt_nus_client_init_param init = {
		.cb = {
			.received = nus_client_received,
			.sent = nus_client_sent,
			.unsubscribed = nus_client_unsubscribed,
		},
	};
	return bt_nus_client_init(&peer->nus, &init);
}

int ble_uart_init(const struct ble_uart_callbacks *callbacks)
{
	int err;

	if (!atomic_cas(&init_attempted, 0, 1)) {
		return -EALREADY;
	}
	if (callbacks) {
		(void)ble_uart_set_callbacks(callbacks);
	}

	err = load_saved_peers();
	if (err != 0) {
		return err;
	}

	err = bt_enable(NULL);
	if (err != 0) {
		LOG_ERR("Bluetooth initialization failed: %d", err);
		return err;
	}

	err = bt_nus_init(&nus_server_callbacks);
	if (err != 0) {
		LOG_ERR("NUS server initialization failed: %d", err);
		return err;
	}

	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		nus_client_callbacks_init(&central_peers[i]);
	}

	err = bt_le_scan_cb_register(&scan_callbacks);
	if (err != 0) {
		LOG_ERR("Could not register BLE scan callback: %d", err);
		return err;
	}

	atomic_set(&initialized, 1);
	LOG_INF("Bluetooth NUS initialized; loaded %u saved peers",
		(unsigned int)saved_peer_count);
	return 0;
}

int ble_uart_set_callbacks(const struct ble_uart_callbacks *callbacks)
{
	k_spinlock_key_t key = k_spin_lock(&callback_lock);

	if (callbacks) {
		app_callbacks = *callbacks;
	} else {
		memset(&app_callbacks, 0, sizeof(app_callbacks));
	}

	k_spin_unlock(&callback_lock, key);
	return 0;
}

int ble_uart_set_roles(uint8_t roles)
{
	if (roles & ~BLE_UART_ROLE_MASK) {
		return -EINVAL;
	}
	if (!atomic_get(&initialized)) {
		return -EACCES;
	}

	atomic_set(&requested_roles, roles);
	(void)k_work_submit(&roles_work);
	return 0;
}

int ble_uart_connect(const struct ble_uart_device *device)
{
	int err;

	if (!atomic_get(&initialized)) {
		return -EACCES;
	}
	if (!device || !device->connectable ||
	    bt_addr_le_cmp(&device->address, BT_ADDR_LE_ANY) == 0) {
		return -EINVAL;
	}
	if (!(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
		return -EACCES;
	}
	if (!bt_addr_le_is_identity(&device->address)) {
		return -ENOTSUP;
	}
	k_spinlock_key_t key = k_spin_lock(&peers_lock);
	bool already_connected = central_address_in_use_locked(&device->address);
	k_spin_unlock(&peers_lock, key);
	if (already_connected) {
		return -EALREADY;
	}

	err = add_saved_peer_internal(device);
	if (err != 0) {
		return err;
	}

	k_mutex_lock(&connect_mutex, K_FOREVER);
	err = start_central_connection(device);
	k_mutex_unlock(&connect_mutex);
	return err;
}

int ble_uart_disconnect(const bt_addr_le_t *address)
{
	struct bt_conn *conn = NULL;
	enum ble_uart_role role = BLE_UART_ROLE_CENTRAL;
	k_spinlock_key_t key;

	if (!address) {
		return -EINVAL;
	}

	key = k_spin_lock(&peers_lock);
	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		if (central_peers[i].used &&
		    bt_addr_le_cmp(&central_peers[i].device.address, address) == 0) {
			conn = connection_ref(central_peers[i].conn);
			break;
		}
	}
	if (!conn) {
		for (size_t i = 0; i < ARRAY_SIZE(peripheral_peers); i++) {
			if (peripheral_peers[i].used &&
			    bt_addr_le_cmp(&peripheral_peers[i].device.address,
					   address) == 0) {
				conn = connection_ref(peripheral_peers[i].conn);
				role = BLE_UART_ROLE_PERIPHERAL;
				break;
			}
		}
	}
	k_spin_unlock(&peers_lock, key);

	if (!conn) {
		return -ENOTCONN;
	}

	int err = bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
	bt_conn_unref(conn);
	if (err != 0) {
		notify_role_error(role, err);
	}
	return err;
}

int ble_uart_forget_device(const bt_addr_le_t *address)
{
	struct ble_uart_device snapshot[BLE_UART_MAX_CENTRAL_PEERS];
	size_t count;
	bool found = false;
	int err;

	if (!atomic_get(&initialized)) {
		return -EACCES;
	}
	if (!address) {
		return -EINVAL;
	}

	k_mutex_lock(&storage_mutex, K_FOREVER);
	k_spinlock_key_t key = k_spin_lock(&saved_lock);
	for (size_t i = 0; i < saved_peer_count; i++) {
		if (bt_addr_le_cmp(&saved_peers[i].address, address) == 0) {
			for (size_t j = i + 1; j < saved_peer_count; j++) {
				saved_peers[j - 1] = saved_peers[j];
			}
			saved_peer_count--;
			memset(&saved_peers[saved_peer_count], 0,
			       sizeof(saved_peers[0]));
			found = true;
			break;
		}
	}
	count = saved_peer_count;
	memcpy(snapshot, saved_peers, count * sizeof(snapshot[0]));
	k_spin_unlock(&saved_lock, key);

	if (!found) {
		k_mutex_unlock(&storage_mutex);
		return -ENOENT;
	}

	err = persist_saved_peers(snapshot, count);
	if (err != 0) {
		(void)load_saved_peers();
	}
	k_mutex_unlock(&storage_mutex);
	return err;
}

int ble_uart_get_connected_devices(struct ble_uart_device *devices,
				   size_t capacity, size_t *count)
{
	size_t total = 0;
	k_spinlock_key_t key;

	if (!count || (capacity != 0 && !devices)) {
		return -EINVAL;
	}
	if (!atomic_get(&initialized)) {
		return -EACCES;
	}

	key = k_spin_lock(&peers_lock);
	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		if (central_peers[i].used && central_peers[i].nus_ready) {
			if (total < capacity) {
				devices[total] = central_peers[i].device;
			}
			total++;
		}
	}
	for (size_t i = 0; i < ARRAY_SIZE(peripheral_peers); i++) {
		if (peripheral_peers[i].used) {
			if (total < capacity) {
				devices[total] = peripheral_peers[i].device;
			}
			total++;
		}
	}
	k_spin_unlock(&peers_lock, key);

	*count = total;
	return total > capacity ? -ENOSPC : 0;
}

int ble_uart_get_autoconnect_devices(struct ble_uart_device *devices,
				     size_t capacity, size_t *count)
{
	if (!count || (capacity != 0 && !devices)) {
		return -EINVAL;
	}
	if (!atomic_get(&initialized)) {
		return -EACCES;
	}

	*count = saved_peers_snapshot(devices, capacity);
	return *count > capacity ? -ENOSPC : 0;
}

uint8_t ble_uart_get_roles(void)
{
	return (uint8_t)atomic_get(&requested_roles);
}

bool ble_uart_is_connected(enum ble_uart_role role)
{
	switch (role) {
	case BLE_UART_ROLE_CENTRAL:
		return any_central_peer_ready();
	case BLE_UART_ROLE_PERIPHERAL:
		return any_peripheral_peer_connected();
	default:
		return false;
	}
}

int ble_uart_send_to(const bt_addr_le_t *address, const uint8_t *data,
		     uint16_t len)
{
	struct central_peer *peer = NULL;
	k_spinlock_key_t key;
	int err;

	if (!atomic_get(&initialized)) {
		return -EACCES;
	}
	if (!address || !data || len == 0) {
		return -EINVAL;
	}
	if (!(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
		return -EACCES;
	}

	key = k_spin_lock(&peers_lock);
	for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
		if (central_peers[i].used && central_peers[i].nus_ready &&
		    bt_addr_le_cmp(&central_peers[i].device.address, address) == 0) {
			peer = &central_peers[i];
			break;
		}
	}
	k_spin_unlock(&peers_lock, key);

	if (!peer) {
		return -ENOTCONN;
	}

	err = bt_nus_client_send(&peer->nus, data, len);
	return err;
}

int ble_uart_send(enum ble_uart_role role, const uint8_t *data, uint16_t len)
{
	if (!atomic_get(&initialized)) {
		return -EACCES;
	}
	if (!data || len == 0) {
		return -EINVAL;
	}

	if (role == BLE_UART_ROLE_PERIPHERAL) {
		if (!(atomic_get(&requested_roles) & BLE_UART_ROLE_PERIPHERAL)) {
			return -EACCES;
		}
		if (!any_peripheral_peer_connected()) {
			return -ENOTCONN;
		}
		return bt_nus_send(NULL, data, len);
	}

	if (role == BLE_UART_ROLE_CENTRAL) {
		bt_addr_le_t address;
		size_t ready_count = 0;
		k_spinlock_key_t key;

		if (!(atomic_get(&requested_roles) & BLE_UART_ROLE_CENTRAL)) {
			return -EACCES;
		}
		key = k_spin_lock(&peers_lock);
		for (size_t i = 0; i < ARRAY_SIZE(central_peers); i++) {
			if (central_peers[i].used && central_peers[i].nus_ready) {
				address = central_peers[i].device.address;
				ready_count++;
			}
		}
		k_spin_unlock(&peers_lock, key);

		if (ready_count == 0) {
			return -ENOTCONN;
		}
		if (ready_count > 1) {
			return -EDESTADDRREQ;
		}
		return ble_uart_send_to(&address, data, len);
	}

	return -EINVAL;
}
