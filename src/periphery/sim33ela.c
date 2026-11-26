#include "sim33ela.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(gnss, LOG_LEVEL_DBG);

#define GNSS_MODEM DEVICE_DT_GET(DT_ALIAS(gnss))

struct gnss_data gnss_curent_data;
struct gnss_satellite gnss_cur_satellites[99] = {0};
uint8_t gnss_satellites_count = 0;

bool updated = false;

/* Колбэк, который вызывается при обновлении навигационных данных */
static void gnss_data_cb(const struct device *dev, const struct gnss_data *data)
{
  gnss_curent_data = *data;
  updated = true;
}
GNSS_DATA_CALLBACK_DEFINE(GNSS_MODEM, gnss_data_cb);

static void gnss_satellites_cb(const struct device *dev, const struct gnss_satellite *satellites,
			       uint16_t size)
{
  uint16_t gnss_sys;
  //clean list
  if(size > 0){
    gnss_sys = satellites[0].system;
    for(uint8_t i=0; i < gnss_satellites_count; ++i){
      //delet item
      if(gnss_cur_satellites[i].system == gnss_sys){
        for(uint8_t j=i; j < gnss_satellites_count-1; ++j){
          gnss_cur_satellites[j] = gnss_cur_satellites[j+1];
        }
        --gnss_satellites_count;
        --i;
      }
    }
    //add new items
  	for (uint8_t i = 0; i < size; ++i) {
      gnss_cur_satellites[gnss_satellites_count + i] = satellites[i];
	  }
    //update counter
    gnss_satellites_count = gnss_satellites_count+(uint8_t)(size);
  }
}
GNSS_SATELLITES_CALLBACK_DEFINE(GNSS_MODEM, gnss_satellites_cb);

//-----------------
uint8_t GPSutc_hour(){return gnss_curent_data.utc.hour;}
uint8_t GPSutc_minute(){return gnss_curent_data.utc.minute;}
uint8_t GPSTime_second(){return gnss_curent_data.utc.millisecond / 1000;}
//-----------------
double GPSSpeed_mps(){return gnss_curent_data.nav_data.speed / 1000;}
double GPSSpeed_kmph(){return gnss_curent_data.nav_data.speed * 0.0036;}

bool GPSLocation_isUpdated(){return updated;}

double GPSLocation_lat()
{
  updated = false;
  return gnss_curent_data.nav_data.latitude / 1000000000.0;
}

double GPSLocation_lng()
{
  updated = false;
  return gnss_curent_data.nav_data.longitude / 1000000000.0;
}

double GPSAltitude_meters(){return gnss_curent_data.nav_data.altitude / 1000;}

uint8_t GPSFix(){return gnss_curent_data.info.fix_quality;}
