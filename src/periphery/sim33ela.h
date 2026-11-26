#ifndef _GPS_PARCER_H_
#define _GPS_PARCER_H_

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/drivers/gnss.h>

#define _GPS_MPH_PER_KNOT 1.15077945
#define _GPS_MPS_PER_KNOT 0.51444444
#define _GPS_KMPH_PER_KNOT 1.852
#define _GPS_MILES_PER_METER 0.00062137112
#define _GPS_KM_PER_METER 0.001
#define _GPS_FEET_PER_METER 3.2808399
#define _GPS_MAX_FIELD_SIZE 20

//*************
typedef struct 
{
   uint16_t deg;
   uint32_t billionths;
   bool negative;
}sRawDegrees;


void RawDegrees_clear(sRawDegrees *degress);
//*************
typedef struct 
{
   bool valid, updated;
   sRawDegrees rawLatData;
   sRawDegrees rawLngData;
   sRawDegrees rawNewLatData;
   sRawDegrees rawNewLngData;
   uint32_t lastCommitTime;
}sGPSLocation;

bool GPSLocation_isValid();
bool GPSLocation_isUpdated();
uint32_t GPSLocation_age(uint32_t currentTime);

sRawDegrees GPSLocation_rawLat();
sRawDegrees GPSLocation_rawLng();

double GPSLocation_lat();
double GPSLocation_lng();
//*************
typedef struct
{
   bool valid, updated;
   uint32_t date, newDate;
   uint32_t lastCommitTime;
}sGPSDate;

bool GPSDate_isValid();
bool GPSDate_isUpdated();
uint32_t GPSDate_age(uint32_t currentTime);
uint32_t GPSDate_value();

uint16_t GPSDate_year();
uint8_t GPSDate_month();
uint8_t GPSDate_day();

//*************
typedef struct 
{
   bool valid, updated;
   uint32_t curTime, newTime;
   uint32_t lastCommitTime;
}sGPSTime;

bool GPSTime_isValid();
bool GPSTime_isUpdated();
uint32_t GPSTime_age(uint32_t currentTime);

uint32_t GPSTime_value();
uint8_t GPSutc_hour();
uint8_t GPSutc_minute();
uint8_t GPSTime_second();
uint8_t GPSTime_centisecond();

//*************
typedef struct
{
   bool valid, updated;
   uint32_t lastCommitTime;
   uint32_t val, newval;
}sGPSInteger;

bool GPSInteger_isValid(sGPSInteger *gInt);
bool GPSInteger_isUpdated(sGPSInteger *gInt);
uint32_t GPSInteger_age(sGPSInteger *gInt, uint32_t currentTime);
uint32_t GPSInteger_value(sGPSInteger *gInt);

//*************
//*************
double GPSSpeed_mps();
double GPSSpeed_kmph();
//*************
double GPSCourse_deg();
//*************
double GPSAltitude_meters();
double GPSAltitude_feet();
//*************
// struct TinyGPSHDOP : TinyGPSDecimal
uint8_t GPSFix();
uint8_t GPSsatellites();
//*************
// struct TinyGPSHDOP : TinyGPSDecimal
double GPSHDOP_hdop();
//*************


double GPSdistanceBetween(double lat1, double long1, double lat2, double long2);
double GPScourseTo(double lat1, double long1, double lat2, double long2);
const char *GPScardinal(double course);

uint32_t charsProcessed();
uint32_t sentencesWithFix();
uint32_t failedChecksum();
uint32_t passedChecksum();
// internal utilities
int GPSfromHex(char a);
bool GPSendOfTermHandler();
bool GPSencode (char c);

extern struct gnss_data gnss_curent_data;
extern struct gnss_satellite gnss_cur_satellites[];
extern uint8_t gnss_satellites_count;

#endif
