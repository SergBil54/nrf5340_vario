#ifndef _MADQWICK_H_
#define _MADQWICK_H_
    void madgwick_9axis_update(float gx, float gy, float gz, float ax, float ay, float az, float mx, float my, float mz);
    void get_euler_angles(float *r, float *p, float *y);
    void get_compensated_heading(float *heading);
    void calculate_mag_declination(float lat, float lon);
#endif