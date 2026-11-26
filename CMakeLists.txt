cmake_minimum_required(VERSION 3.20.0)

# set(CONFIG_APPLICATION_DEFINED_SYSCALL true)
# set(CONFIG_EMIT_ALL_SYSCALLS true)
# list(APPEND ZEPHYR_EXTRA_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/drivers)
# set(ZEPHYR_EXTRA_MODULES ${ZEPHYR_EXTRA_MODULES})
set(KCONFIG_WARN_AS_ERROR FALSE)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(nrf5340_vario)

# 2. Передаем Kconfig переменные компилятору
target_compile_definitions(app PRIVATE
    -DCONFIG_USBD_MTP_LOG_LEVEL=4
    -DCONFIG_USBD_MTP_INSTANCES_COUNT=1
    -DCONFIG_USBD_MTP_STORAGES_PER_INSTANCE=2
    -DCONFIG_USBD_MTP_MAX_HANDLES=12
    # -DMAX_FILE_NAME=255
    -DCONFIG_SAMPLE_USBD_MANUFACTURER="Sergey Bilyk"
    -DCONFIG_SAMPLE_USBD_PRODUCT="XCvario device"
    -DCONFIG_SAMPLE_USBD_VID=0x1915
    -DCONFIG_SAMPLE_USBD_PID=0x5340
    -DCONFIG_SAMPLE_USBD_MAX_POWER=125
)

add_subdirectory(src)
add_subdirectory(src/periphery)
add_subdirectory(src/periphery/audio)
add_subdirectory(src/periphery/modules)
add_subdirectory(src/periphery/utils)
add_subdirectory(gui)

include_directories(src)
include_directories(src/periphery/audio)
include_directories(src/periphery/modules)
include_directories(src/periphery/utils)
include_directories(gui)

# Добавляем локальную папку include (если вы положили туда usbd_mtp.h)
target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Принудительно открываем доступ к скрытой (private) заголовочной структуре USB-стека Zephyr,
# так как классы USB Next обращаются к внутренним хидерам подсистемы subsys/usb
target_include_directories(app PRIVATE ${ZEPHYR_BASE}/subsys/usb/device_next)

FILE(GLOB app_sources src/*.c)

target_sources(app PRIVATE 
    src/main.c 
    src/usbd_init.c
    src/usbd_mtp.c 
    src/usbd_mtp_class.c)

# 6. Регистрация итерируемой секции для CMake-генератора линкера (Новый пайплайн v3.4.0)
zephyr_iterable_section(NAME usbd_mtp_instance GROUP ROM_REGION SUBALIGN 4)
# 7. Принудительное подключение файла .ld для классического ld шаблона линкера
zephyr_linker_sources(SECTIONS ${CMAKE_CURRENT_SOURCE_DIR}/linker/app_linker.ld)