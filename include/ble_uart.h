#ifndef BLE_UART_H
#define BLE_UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/bluetooth/addr.h>

#define BLE_UART_DEVICE_NAME_MAX 32
#define BLE_UART_MAX_CENTRAL_PEERS 8
#define BLE_UART_MAX_PERIPHERAL_PEERS 2
#define BLE_UART_MAX_CONNECTED_DEVICES \
	(BLE_UART_MAX_CENTRAL_PEERS + BLE_UART_MAX_PERIPHERAL_PEERS)

enum ble_uart_role {
	BLE_UART_ROLE_CENTRAL = 1U << 0,
	BLE_UART_ROLE_PERIPHERAL = 1U << 1,
};

#define BLE_UART_ROLE_MASK \
	(BLE_UART_ROLE_CENTRAL | BLE_UART_ROLE_PERIPHERAL)

struct ble_uart_device {
	bt_addr_le_t address;
	char name[BLE_UART_DEVICE_NAME_MAX];
	int8_t rssi;
	enum ble_uart_role role;
	bool connectable;
	bool has_nus;
	bool connected;
	bool auto_connect;
};

struct ble_uart_callbacks {
	/* Обратные вызовы могут выполняться в потоке Bluetooth или системной очереди работ. */
	/* Указатель на устройство действителен только до возврата из обратного вызова. */
	void (*device_found)(const struct ble_uart_device *device);
	/* Событие общего состояния роли и события соединения с отдельными устройствами. */
	void (*connection_changed)(enum ble_uart_role role, bool connected);
	/* Указатели на устройство и принятые данные действительны только во время вызова. */
	void (*peer_connection_changed)(const struct ble_uart_device *device,
					bool connected);
	/* Указатель на принятые данные действителен только во время вызова. */
	void (*data_received)(enum ble_uart_role role, const uint8_t *data,
			      uint16_t len);
	void (*peer_data_received)(const struct ble_uart_device *device,
				   const uint8_t *data, uint16_t len);
	void (*send_complete)(enum ble_uart_role role, int err);
	void (*peer_send_complete)(const struct ble_uart_device *device, int err);
	void (*role_error)(enum ble_uart_role role, int err);
};

/**
 * Инициализировать Bluetooth, сервер и клиент NUS, а также сканирование
 * в роли центрального устройства.
 *
 * Обе роли остаются выключенными до вызова ble_uart_set_roles().
 */
int ble_uart_init(const struct ble_uart_callbacks *callbacks);

/** Заменить обратные вызовы приложения; передать NULL, чтобы удалить их. */
int ble_uart_set_callbacks(const struct ble_uart_callbacks *callbacks);

/**
 * Установить битовую маску требуемых ролей. Включение и выключение ролей
 * выполняется асинхронно.
 * Центральная роль постоянно сканирует эфир и сообщает обо всех найденных
 * BLE-устройствах через device_found, затем подключается к сохранённым
 * устройствам (до восьми одновременных соединений центральной роли).
 * Передать BLE_UART_ROLE_MASK, чтобы включить обе роли, или 0, чтобы
 * выключить обе.
 */
int ble_uart_set_roles(uint8_t roles);

/**
 * Подключиться в роли центрального устройства к устройству, ранее
 * обнаруженному через device_found.
 * Выбранное устройство должно принимать подключения и иметь постоянный
 * публичный или статический случайный адрес. Адрес сохраняется в
 * /nand/config/bt_conn.conf для повторного подключения после перезапуска.
 * Наличие NUS проверяется после подключения. На время подключения
 * сканирование останавливается.
 */
int ble_uart_connect(const struct ble_uart_device *device);

/** Отключиться от устройства по адресу, не удаляя его из списка автоподключения. */
int ble_uart_disconnect(const bt_addr_le_t *address);

/** Удалить устройство из списка автоподключения; активное соединение не меняется. */
int ble_uart_forget_device(const bt_addr_le_t *address);

/**
 * Скопировать подключённые устройства NUS в массив devices.
 * В count записывается общее количество устройств.
 * Возвращает -ENOSPC, если размер массива меньше общего количества устройств.
 */
int ble_uart_get_connected_devices(struct ble_uart_device *devices,
				   size_t capacity, size_t *count);

/** Скопировать сохранённый список автоподключения в массив devices. */
int ble_uart_get_autoconnect_devices(struct ble_uart_device *devices,
				     size_t capacity, size_t *count);

/** Получить установленную маску ролей; включение ролей могло ещё не завершиться. */
uint8_t ble_uart_get_roles(void);

/** Проверить, есть ли у роли действующее соединение NUS. */
bool ble_uart_is_connected(enum ble_uart_role role);

/**
 * Отправить данные NUS с использованием указанной роли.
 *
 * При отправке в центральной роли данные должны оставаться действительными
 * до вызова send_complete. Если подключено несколько устройств в центральной
 * роли, используйте ble_uart_send_to().
 * При отправке в периферийной роли данные направляются всем подключённым
 * клиентам NUS.
 * Обратные вызовы выполняются в потоке Bluetooth или системной очереди работ
 * и не должны блокироваться.
 */
int ble_uart_send(enum ble_uart_role role, const uint8_t *data, uint16_t len);

/** Отправить данные NUS указанному устройству, подключённому центральной ролью. */
int ble_uart_send_to(const bt_addr_le_t *address, const uint8_t *data,
		     uint16_t len);

#endif /* BLE_UART_H */
