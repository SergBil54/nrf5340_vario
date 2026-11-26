#include "explorer.h"

LOG_MODULE_REGISTER(explorer);

#define SD_DISK_DRIVE_NAME "sd"
#define NAND_DISK_DRIVE_NAME "nand"
#define SD_MOUNT_PT "/"SD_DISK_DRIVE_NAME":"
#define NAND_MOUNT_PT NAND_DISK_DRIVE_NAME
#define MAX_PATH 128

// defualt config file
static const char default_config_file[] =\
"#XC Vario configure file\n\
serialNumber=\n\
firmwareVersion=\n\
# supported Bluetooth protocols are None, XCTRACER, LK8EX1, LXWP0, FlyNet, and BlueFly\n\
bluetoothProtocol=XCTRACER\n\
forwardGNSSSentences=None\n\
\n\
# supported GNSS systems are GPS, Glonas, All\n\
# GNSSSystem=GPS\n\
\n\
# supported log formats are None, IGC, and KML\n\
logFormat=None\n\
autoFlightDetection=\n\
pilotName=\n\
passengerName=\n\
gliderType=\n\
gliderId=\n\
\n\
# supported vario tones are None, XCTRACER, and BlueFly\n\
varioTone=Custom \n\
ClimbToneOnThreshold=0.1\n\
ClimbToneOffThreshold=0.05\n\
SinkToneOnThreshold=-0.7\n\
SinkToneOffThreshold=-0.6\n\
tone=-1000,200,200,100 \n\
tone=-300,293,200,100 \n\
tone=-200,369,200,100 \n\
tone=-100,440,200,100 \n\
tone=-50,475,600,100 \n\
tone=9,493,600,50 \n\
tone=10,550,550,50 \n\
tone=100,595,500,50 \n\
tone=200,675,400,50 \n\
tone=300,745,310,50 \n\
tone=500,880,250,50 \n\
tone=1000,1108,200,50";

static FATFS fat_fs;
static struct fs_littlefs lfs_data;
/* Инфо монтирования SD */
static struct fs_mount_t sd_mp = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
};
/* Инфо монтирования внешней QSPI флешки */
static struct fs_mount_t nand_mp = {
	.type = FS_LITTLEFS,
	.fs_data = &lfs_data,
	.storage_dev = (void *)DT_FIXED_PARTITION_ID(DT_NODELABEL(lfs_partition)), /* ID из Devicetree */
    .mnt_point = NAND_MOUNT_PT,
};

static const char *sd_disk_mount_pt = SD_MOUNT_PT;

int explorer_format_disc(char* disk)
{
	int rc;

	if (strcmp(disk, SD_DISK_DRIVE_NAME) == 0) {
		rc = fs_mkfs(FS_FATFS, (uintptr_t)sd_disk_mount_pt, NULL, 0);
	} else if (strcmp(disk, NAND_DISK_DRIVE_NAME) == 0) {
		rc = fs_mkfs(FS_LITTLEFS, (uintptr_t)nand_mp.storage_dev, nand_mp.fs_data, 0);
	} else {
		LOG_ERR("Unknown disk for format: %s", disk);
		return -EINVAL;
	}

	if (rc < 0) {
		LOG_ERR("Format of %s failed (%d)", disk, rc);
		return rc;
	}

	LOG_INF("Format of %s successful", disk);
	return rc;
}

/*
*  Note the fatfs library is able to mount only strings inside _VOLUME_STRS
*  in ffconf.h
*/
int explorer_mount_disk(char* disk)
{
	int res;
	LOG_INF("Try mount %s disk", disk);

	/* 1. СЦЕНАРИЙ ДЛЯ SD-КАРТЫ (FATFS) */
	if (strcmp(disk, SD_DISK_DRIVE_NAME) == 0) {
		do {
			uint64_t memory_size_mb;
			uint32_t block_count;
			uint32_t block_size;

			if (disk_access_init("SD") != 0) {
				LOG_ERR("Storage init ERROR!");
				break;
			}

			if (disk_access_ioctl("SD", DISK_IOCTL_GET_SECTOR_COUNT, &block_count)) {
				LOG_ERR("Unable to get sector count");
				break;
			}
			LOG_INF("Block count %u", block_count);

			if (disk_access_ioctl("SD", DISK_IOCTL_GET_SECTOR_SIZE, &block_size)) {
				LOG_ERR("Unable to get sector size");
				break;
			}
			LOG_INF("Sector size %u", block_size);

			memory_size_mb = (uint64_t)block_count * block_size;
			LOG_INF("Memory Size(MB) %u", (uint32_t)(memory_size_mb >> 20));
		} while (0);

		sd_mp.mnt_point = sd_disk_mount_pt;
		res = fs_mount(&sd_mp);

		if (res == 0) {
			LOG_INF("SD Disk mounted.");
			return 0;
		} else {
			LOG_ERR("Error mounting SD disk (%d).", res);
			return 1;
		}
	} 
	LOG_ERR("Unknown disk requested: %s", disk);
	return 1;
}

bool explorer_check_filesystem(char* disk)
{
	struct fs_dirent fd;
	char str[40];
	sprintf(str, "%s/config",disk);
	if(0>fs_stat(str,&fd))	return false;
	sprintf(str, "%s/log",disk);
	if(0>fs_stat(str,&fd))	return false;
	sprintf(str, "%s/fly",disk);
	if(0>fs_stat(str,&fd))	return false;
	sprintf(str, "%s/map",disk);
	if(0>fs_stat(str,&fd))	return false;
	sprintf(str, "%s/waypoint",disk);
	if(0>fs_stat(str,&fd))	return false;
	return true;
}

bool explorer_recovery_fs(char* disk)
{
	struct fs_file_t file;
	fs_file_t_init(&file);
	//create folders
	char str[40];
	sprintf(str, "%s/config",disk);
	fs_mkdir(str);
	sprintf(str, "%s/log",disk);
	fs_mkdir(str);
	sprintf(str, "%s/fly",disk);
	fs_mkdir(str);
	sprintf(str, "%s/map",disk);
	fs_mkdir(str);
	sprintf(str, "%s/waypoint",disk);
	fs_mkdir(str);
	//create files
	sprintf(str, "%s/config/config.txt",disk);
	if (fs_open(&file, str, FS_O_CREATE | FS_O_RDWR) != 0) {
		LOG_ERR("Failed to create file config.txt");
		return false;
	}else{
		fs_write(&file, default_config_file, sizeof(default_config_file));
		fs_close(&file);
	}
	sprintf(str, "%s/config/settings.txt",disk);
	if (fs_open(&file, str, FS_O_CREATE) != 0) {
		LOG_ERR("Failed to create file settings.txt");
		return false;
	}
	fs_close(&file);

	return true;
}

/* List dir entry by path
 *
 * @param path Absolute path to list
 *
 * @return Negative errno code on error, number of listed entries on
 *         success.
 */
int lsdir(const char *path)
{
	int res;
	struct fs_dir_t dirp;
	static struct fs_dirent entry;
	int count = 0;

	fs_dir_t_init(&dirp);

	/* Verify fs_opendir() */
	res = fs_opendir(&dirp, path);
	if (res) {
		printk("Error opening dir %s [%d]\n", path, res);
		return res;
	}

	printk("\nListing dir %s ...\n", path);
	for (;;) {
		/* Verify fs_readdir() */
		res = fs_readdir(&dirp, &entry);

		/* entry.name[0] == 0 means end-of-dir */
		if (res || entry.name[0] == 0) {
			break;
		}

		if (entry.type == FS_DIR_ENTRY_DIR) {
			printk("[DIR ] %s\n", entry.name);
		} else {
			printk("[FILE] %s (size = %zu)\n",
				entry.name, entry.size);
		}
		count++;
	}

	/* Verify fs_closedir() */
	fs_closedir(&dirp);
	if (res == 0) {
		res = count;
	}

	return res;
}

int explorer_file_gets(struct fs_file_t *file, char* buff, int len)
{
	int nc = 0;
	char *p = buff;
	char s;
	
	len -= 1;	/* Make a room for the terminator */
	while (nc < len) {
		if (1 != fs_read(file, &s, 1)) break;		/* EOF? */
		if (s == '\r') continue;
		*p++ = (char)s; nc++;
		if (s == '\n') break;
	}
	*p = 0;		/* Terminate the string */
	return nc/* ? buff : 0*/;	/* When no data read due to EOF or error, return with error. */
}
