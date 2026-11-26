#include "ble_ui.h"
#include "app_gui.h"
#include "vario_state.h"

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(ble_ui);

void ble_ui_init(void)
{
    exec_pointer = ble_ui_process;
    system_state.curent_screen = EXEC_SCREEN;
}

void ble_ui_exit(void)
{
    system_state.keybord.settings = &keybord_menu_screen;
    exec_pointer = NULL;
    system_state.curent_screen = MENU_SCREEN;
}

void ble_ui_process(void)
{
    char tmp_str[20];

    // header
    UG_FontSelect(&FONT_16X26);
    UG_FontSetHSpace(0);
    UG_FillFrame(0,21,364,48,UG_BLACK);
    UG_SetBackcolor(UG_BLACK);
    UG_SetForecolor(UG_WHITE);
    UG_PutString(3,22,"BLOOETOOTH");
    // list
    UG_SetBackcolor(UG_WHITE);
    UG_SetForecolor(UG_BLACK);




}


void on_device_found(const struct ble_uart_device *device)
{
    char address[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(&device->address, address, sizeof(address));
    LOG_INF("BLE: %s, name='%s', RSSI=%d, connectable=%d, NUS=%d",
        address, device->name, device->rssi,
        device->connectable, device->has_nus);
    /*
     * Здесь передайте КОПИЮ device в очередь UI.
     * Одно устройство может обнаруживаться повторно — обновляйте строку
     * списка по адресу, а не добавляйте дубликат при каждом callback-е.
     */
}

void on_peer_connection_changed(const struct ble_uart_device *device, bool connected)
{
    char address[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(&device->address, address, sizeof(address));
    LOG_INF("%s: %s", connected ? "Connected" : "Disconnected", address);
    /* Передайте копию device и connected в поток UI. */
}

void on_role_connection_changed(enum ble_uart_role role, bool connected)
{
    LOG_INF("BLE role 0x%x: %s",
        (unsigned int)role, connected ? "connected" : "disconnected");
}