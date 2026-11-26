#ifndef _BLE_UI_H_
#define _BLE_UI_H_

#include "ble_uart.h"

void ble_ui_init(void);
void ble_ui_exit(void);
void ble_ui_process(void);

void on_device_found(const struct ble_uart_device *device);
void on_peer_connection_changed(const struct ble_uart_device *device, bool connected);
void on_role_connection_changed(enum ble_uart_role role, bool connected);

#endif