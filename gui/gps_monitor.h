#ifndef _APP_GPS_MONITOR_H_
#define _APP_GPS_MONITOR_H_

#include <stdint.h>

void gps_monitor_init(void);
void gps_monitor_exit(void);
void gps_monitor_process(void);

#endif