/* app_linker.ld */
#include <zephyr/linker/iterable_sections.h>

ITERABLE_SECTION_ROM(usbd_mtp_instance, Z_LINK_ITERABLE_SUBALIGN)