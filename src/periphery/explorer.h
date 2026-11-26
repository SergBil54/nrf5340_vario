#ifndef _PERIPHERY_EXPLORER_H_
#define _PERIPHERY_EXPLORER_H_

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/storage/disk_access.h>
#include <zephyr/logging/log.h>
#include <zephyr/fs/fs.h>
#include <ff.h>

#include <zephyr/fs/littlefs.h>
#include <zephyr/storage/flash_map.h>
#include <lfs.h>

#include <stdbool.h>
void explorer_task(void);

int explorer_format_disc(char* disk);
int explorer_mount_disk(char* disk);
bool explorer_check_filesystem(char* disk);
bool explorer_recovery_fs(char* disk);
int lsdir(const char *path);
int explorer_file_gets(struct fs_file_t *file, char* buff, int len);

#endif
