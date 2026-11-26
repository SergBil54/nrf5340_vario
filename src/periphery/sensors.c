// #include "sensors.h"
// #include "../vario_state.h"
// #include <zephyr/kernel.h>
// #include <zephyr/device.h>
// #include <zephyr/drivers/i2c.h>

// #include <math.h>
// #include "madqwick.h"

// #define LOG_LEVEL CONFIG_LOG_DEFAULT_LEVEL
// #include <zephyr/logging/log.h>
// LOG_MODULE_REGISTER(sensors_task);

//  const struct device *const dev_bmp390 = DEVICE_DT_GET_ONE(bosch_bmp390);
//  const struct device *const dev_bmi270 = DEVICE_DT_GET_ONE(bosch_bmi270);
//  const struct device *const dev_bmm150 = DEVICE_DT_GET_ONE(bosch_bmm150);

// //  struct sensor_value acc[3], gyr[3], mag[3];
// //  struct sensor_value full_scale, sampling_freq, oversampling; 
//  struct sensor_value temp, press, humidity;

// static void imu_work_handler(struct k_work *work);
// static void baro_work_handler(struct k_work *work);

// K_WORK_DEFINE(imu_work, imu_work_handler);
// K_WORK_DEFINE(baro_work, baro_work_handler);

// // void bmp390_trigger_handler(const struct device *dev, const struct sensor_trigger *trig);
// // void imu__trigger_handler(const struct device *dev, const struct sensor_trigger *trig);					 

// static void bmi270_trigger_handler(const struct device *dev,
//                                    const struct sensor_trigger *trig)
// {
//     k_work_submit(&imu_work);
// }

// static void bmp390_trigger_handler(const struct device *dev,
//                                    const struct sensor_trigger *trig)
// {
//     k_work_submit(&baro_work);
// }

// void calibratedAbsoluteDifference(float altitude)
// {
//     system_state.sea_level_prs = (system_state.pressure_sensor_press / pow(1.0f - (altitude / 44307.7f), 5.255302f));
// }
//  int init_baro()
//  {
//  	if (!device_is_ready(dev_bmp390)) {
//  		LOG_ERR("Sensor not ready");
//  		 return 0;
//  	}
//  	struct sensor_trigger trig = {
//          .type = SENSOR_TRIG_DATA_READY,
//          .chan = SENSOR_CHAN_ALL,
//      };

//  	// Set trigger handler
//      if (sensor_trigger_set(dev_bmp390, &trig, bmp390_trigger_handler) < 0) {
//          LOG_ERR("BARO Could not set trigger");
//          return 0;
//      }
//      LOG_INF("BMP390 interrupt started");
//  }

// //  void init_giro() //FIXME
// //  {
// //      struct sensor_value full_scale, sampling_freq, oversampling;

// //      // if (!device_is_ready(dev_bmi270)) { printk("BMI270 error\n"); return 0;}

// //      // printf("Device %p name is %s\n", dev_bmi270, dev_bmi270->name);

// //  	/* Setting scale in G, due to loss of precision if the SI unit m/s^2
// //  	 * is used
// //  	 */
// //  	full_scale.val1 = 2;            /* G */
// //  	full_scale.val2 = 0;
// //  	sampling_freq.val1 = 100;       /* Hz. Performance mode */
// //  	sampling_freq.val2 = 0;
// //  	oversampling.val1 = 1;          /* Normal mode */
// //  	oversampling.val2 = 0;

// //  	// sensor_attr_set(dev_bmi270, SENSOR_CHAN_ACCEL_XYZ, SENSOR_ATTR_FULL_SCALE, &full_scale);
// //  	// sensor_attr_set(dev_bmi270, SENSOR_CHAN_ACCEL_XYZ, SENSOR_ATTR_OVERSAMPLING, &oversampling);
// //  	// /* Set sampling frequency last as this also sets the appropriate
// //  	//  * power mode. If already sampling, change to 0.0Hz before changing
// //  	//  * other attributes
// //  	//  */
// //  	// sensor_attr_set(dev_bmi270, SENSOR_CHAN_ACCEL_XYZ, SENSOR_ATTR_SAMPLING_FREQUENCY, &sampling_freq);

// //  	// /* Setting scale in degrees/s to match the sensor scale */
// //  	// full_scale.val1 = 500;          /* dps */
// //  	// full_scale.val2 = 0;
// //  	// sampling_freq.val1 = 100;       /* Hz. Performance mode */
// //  	// sampling_freq.val2 = 0;
// //  	// oversampling.val1 = 1;          /* Normal mode */
// //  	// oversampling.val2 = 0;
// //  	// sensor_attr_set(dev_bmi270, SENSOR_CHAN_GYRO_XYZ, SENSOR_ATTR_FULL_SCALE, &full_scale);
// //  	// sensor_attr_set(dev_bmi270, SENSOR_CHAN_GYRO_XYZ, SENSOR_ATTR_OVERSAMPLING, &oversampling);
// //  	// /* Set sampling frequency last as this also sets the appropriate
// //  	//  * power mode. If already sampling, change sampling frequency to
// //  	//  * 0.0Hz before changing other attributes
// //  	//  */
// //  	// sensor_attr_set(dev_bmi270, SENSOR_CHAN_GYRO_XYZ, SENSOR_ATTR_SAMPLING_FREQUENCY, &sampling_freq);

// //      // struct sensor_trigger trig = {.type = SENSOR_TRIG_DATA_READY, .chan = SENSOR_CHAN_ALL};
// //      // int err = sensor_trigger_set(dev_bmi270, &trig, imu__trigger_handler);
// //      // if (err) {
// //      //     LOG_ERR("BMI270 Could not set trigger: %d", err);
// //      //     return 0;
// //      // }
// //  	// LOG_INF("BMI270 interrupt started");
  
// //      // if (device_is_ready(dev_bmm150)) { printk("BMM150 error\n"); return 0;}    
// //  }

//  unsigned long vario_prev_timestamp = 0;
//  float calc_vario(void)
//  {
//    float alt_delta;
//    unsigned long timestamp = k_uptime_get();
//    float dt = (timestamp - vario_prev_timestamp)*1e-3f;
//    vario_prev_timestamp = timestamp;
//    alt_delta = system_state.real_altitude - system_state.prew_altitude;
//    system_state.prew_altitude = system_state.real_altitude;

//    system_state.baro_dt = dt;

//    return alt_delta/dt;
//  }
//  float readAltitudeM(double pressure)
//  {
//    return ((1.0f - (float)(pow(pressure / system_state.sea_level_prs, 0.190284f))) * 44307.7f);
//  }

//  float _err_measure = 0.5;  // примерный шум измерений
//  float _q = 0.001;   // скорость изменения значений 0.001-1, варьировать самому

//  double _kalman_gain, _current_estimate;
//  double _err_estimate;
//  double _last_estimate;

//  void imu__trigger_handler(const struct device *dev, const struct sensor_trigger *trig) {
//      struct sensor_value a[3], g[3], m[3];
//      sensor_sample_fetch(dev);
//      sensor_channel_get(dev, SENSOR_CHAN_ACCEL_XYZ, acc);
//      sensor_channel_get(dev, SENSOR_CHAN_GYRO_XYZ, gyr);
  
//      sensor_sample_fetch(dev_bmm150);
//      sensor_channel_get(dev_bmm150, SENSOR_CHAN_MAGN_XYZ, mag);

//      float ax = -sensor_value_to_double(&acc[0]), ay = -sensor_value_to_double(&acc[1]), az = sensor_value_to_double(&acc[2]);
//      float gx = sensor_value_to_double(&gyr[0]), gy= -sensor_value_to_double(&gyr[1]), gz = sensor_value_to_double(&gyr[2]);
//      float mx =  sensor_value_to_double(&mag[1]) - (double)(device_settings.mag_offsets[0]); // Axes aligned
//      float my =  -sensor_value_to_double(&mag[0]) - (double)(device_settings.mag_offsets[1]);
//      float mz =  sensor_value_to_double(&mag[2]) - (double)(device_settings.mag_offsets[2]);

//  	// LOG_INF("ax=%.1f\tay=%.1f\taz=%.1f",ax,ay,az);
//  	// LOG_INF("gx=%.1f\tgy=%.1f\tgz=%.1f",gx,gy,gz);
//  	// LOG_INF("mx=%.1f\tmy=%.1f\tmz=%.1f",mx,my,mz);
//      madgwick_9axis_update(gx, gy, gz, ax, ay, az, mx, my, mz);
//      float r, p, y; 
//  	get_euler_angles(&r, &p, &y);

//      // float world_az = ax*(-sinf(p)) + ay*(sinf(r)*cosf(p)) + az*(cosf(r)*cosf(p)) - 9.81f;
//      // current_vario += world_az * 0.01f;
//  }

//  double median_filter(double new_value)
// {
//     static double buffer[7] = {0};
//     static int index = 0;
//     buffer[index] = new_value;
//     index = (index + 1) % 5;
//     // Copy buffer to a temporary array for sorting
//     double temp[7];
//     for (int i = 0; i < 5; i++) {
//         temp[i] = buffer[i];
//     }
//     // Sort the temporary array
//     for (int i = 0; i < 4; i++) {
//         for (int j = i + 1; j < 5; j++) {
//             if (temp[i] > temp[j]) {
//                 double t = temp[i];
//                 temp[i] = temp[j];
//                 temp[j] = t;
//             }
//         }
//     }
//     // Return the median value
//     return temp[3]; // The middle value in the sorted array
// }
     
// static void imu_work_handler(struct k_work *work)
// {
//     struct sensor_value acc[3], gyr[3], mag[3];

//     if (sensor_sample_fetch(dev_bmi270) < 0 ||
//         sensor_channel_get(dev_bmi270, SENSOR_CHAN_ACCEL_XYZ, acc) < 0 ||
//         sensor_channel_get(dev_bmi270, SENSOR_CHAN_GYRO_XYZ, gyr) < 0) {
//         LOG_ERR("BMI270 read failed");
//         return;
//     }

//     /* BMM150 не обязан иметь собственное прерывание: читаем его при событии BMI270. */
//     if (sensor_sample_fetch(dev_bmm150) < 0 ||
//         sensor_channel_get(dev_bmm150, SENSOR_CHAN_MAGN_XYZ, mag) < 0) {
//         LOG_ERR("BMM150 read failed");
//         return;
//     }

//     float ax = -sensor_value_to_double(&acc[0]);
//     float ay = -sensor_value_to_double(&acc[1]);
//     float az =  sensor_value_to_double(&acc[2]);

//     float gx =  sensor_value_to_double(&gyr[0]);
//     float gy = -sensor_value_to_double(&gyr[1]);
//     float gz =  sensor_value_to_double(&gyr[2]);

//     float mx =  sensor_value_to_double(&mag[1]) - device_settings.mag_offsets[0];
//     float my = -sensor_value_to_double(&mag[0]) - device_settings.mag_offsets[1];
//     float mz =  sensor_value_to_double(&mag[2]) - device_settings.mag_offsets[2];

//     /* Проверьте, что единицы измерения соответствуют ожиданиям вашей реализации Madgwick. */
//     madgwick_9axis_update(gx, gy, gz, ax, ay, az, mx, my, mz);
// }

// static void baro_work_handler(struct k_work *work)
// {
//     struct sensor_value pressure, temperature;

//     if (sensor_sample_fetch(dev_bmp390) < 0 ||
//         sensor_channel_get(dev_bmp390, SENSOR_CHAN_PRESS, &pressure) < 0 ||
//         sensor_channel_get(dev_bmp390, SENSOR_CHAN_AMBIENT_TEMP, &temperature) < 0) {
//         LOG_ERR("BMP390 read failed");
//         return;
//     }

//     /* В Zephyr давление SENSOR_CHAN_PRESS задаётся в kPa; сохраняем в Pa. */
//     double pressure_pa = sensor_value_to_double(&pressure) * 1000.0;

//     system_state.pressure_sensor_ambient_temp =
//         (int32_t)(sensor_value_to_double(&temperature) * 1000.0);
//     system_state.pressure_sensor_press = median_filter(pressure_pa);

//     if (system_state.sea_level_prs > 0.0) {
//         system_state.real_altitude =
//             readAltitudeM(system_state.pressure_sensor_press);
//         system_state.curent_vario = calc_vario();
//     }
// }
    
// //  void bmp390_trigger_handler(const struct device *dev, const struct sensor_trigger *trig)
// //  {
// //  	double tmp;
// //  	if(sensor_sample_fetch(dev_bmp390)<0){
// //  		LOG_ERR("Sample fetch failed");
// //  		return;
// //  	}
// //  	sensor_channel_get(dev_bmp390, SENSOR_CHAN_PRESS, &press);
// //  	sensor_channel_get(dev_bmp390, SENSOR_CHAN_AMBIENT_TEMP, &temp);

// //  	system_state.pressure_sensor_ambient_temp = temp.val1 * 1000 + temp.val2 / 1000;
// //  	tmp = (double)(press.val1) * 1000 + (double)(press.val2) / 1000;

// //  	system_state.pressure_sensor_press = median_filter(tmp);
// //     system_state.real_altitude = readAltitudeM(system_state.pressure_sensor_press);
// //     system_state.curent_vario = calc_vario();
// //  }
				 
// //  int imu_10dof_init(void)
// //  {
// //  	// appGUIinit(); //FIXME
// //  	// init_giro();
// //  	init_baro();
// //     return 0;
// //  }

// int imu_10dof_init(void)
// {
//     if (!device_is_ready(dev_bmp390) ||
//         !device_is_ready(dev_bmi270) ||
//         !device_is_ready(dev_bmm150)) {
//         LOG_ERR("One or more sensors are not ready");
//         return -ENODEV;
//     }

//     const struct sensor_trigger data_ready = {
//         .type = SENSOR_TRIG_DATA_READY,
//         .chan = SENSOR_CHAN_ALL,
//     };

//     int ret = sensor_trigger_set(dev_bmi270, &data_ready,
//                                  bmi270_trigger_handler);
//     if (ret < 0) {
//         LOG_ERR("BMI270 trigger setup failed: %d", ret);
//         return ret;
//     }

//     ret = sensor_trigger_set(dev_bmp390, &data_ready,
//                              bmp390_trigger_handler);
//     if (ret < 0) {
//         LOG_ERR("BMP390 trigger setup failed: %d", ret);
//         return ret;
//     }

//     LOG_INF("BMI270 and BMP390 triggers enabled");
//     return 0;
// }
#include "sensors.h"
#include "../vario_state.h"

#include <errno.h>
#include <math.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>

#define LOG_LEVEL CONFIG_LOG_DEFAULT_LEVEL
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(sensors_task);

#define BMI270_ODR_HZ       3200
#define BMM150_PERIOD_MS    50
#define IMU_FILTER_CUTOFF_HZ 20.0f
#define SENSOR_THREAD_STACK 2048
#define SENSOR_THREAD_PRIO  5

/* Vario filter: 0 = off, 1 = low-pass, 2 = Kalman. */
#define VARIO_FILTER_MODE 1
#define VARIO_LPF_TAU_SEC 0.3f
#define VARIO_KALMAN_PROCESS_NOISE 1000.0f
#define VARIO_KALMAN_MEASUREMENT_NOISE 2500.0f

const struct device *const dev_bmp390 = DEVICE_DT_GET_ONE(bosch_bmp390);
const struct device *const dev_bmi270 = DEVICE_DT_GET_ONE(bosch_bmi270);
const struct device *const dev_bmm150 = DEVICE_DT_GET_ONE(bosch_bmm150);

K_SEM_DEFINE(bmi270_data_ready, 0, 32);
K_SEM_DEFINE(bmp390_data_ready, 0, 32);

static void bmi270_process_thread(void *a, void *b, void *c);
static void bmp390_process_thread(void *a, void *b, void *c);

K_THREAD_DEFINE(bmi270_process_tid, SENSOR_THREAD_STACK,
                bmi270_process_thread, NULL, NULL, NULL,
                SENSOR_THREAD_PRIO, 0, 0);

K_THREAD_DEFINE(bmp390_process_tid, SENSOR_THREAD_STACK,
                bmp390_process_thread, NULL, NULL, NULL,
                SENSOR_THREAD_PRIO, 0, 0);

static void bmi270_trigger_handler(const struct device *dev,
                                   const struct sensor_trigger *trig)
{
    k_sem_give(&bmi270_data_ready);
}

static void bmp390_trigger_handler(const struct device *dev,
                                   const struct sensor_trigger *trig)
{
    k_sem_give(&bmp390_data_ready);
}

static int bmi270_set_rate(const struct device *dev, int hz)
{
    const struct sensor_value rate = {
        .val1 = hz,
        .val2 = 0,
    };
    int ret;

    ret = sensor_attr_set(dev, SENSOR_CHAN_ACCEL_XYZ,
                          SENSOR_ATTR_SAMPLING_FREQUENCY, &rate);
    if (ret < 0) {
        LOG_ERR("BMI270 accelerometer ODR setup failed: %d", ret);
        return ret;
    }

    ret = sensor_attr_set(dev, SENSOR_CHAN_GYRO_XYZ,
                          SENSOR_ATTR_SAMPLING_FREQUENCY, &rate);
    if (ret < 0) {
        LOG_ERR("BMI270 gyroscope ODR setup failed: %d", ret);
        return ret;
    }

    return 0;
}

void calibratedAbsoluteDifference(float altitude)
{
    system_state.sea_level_prs =
        system_state.pressure_sensor_press /
        pow(1.0f - (altitude / 44307.7f), 5.255302f);
}

unsigned long vario_prev_timestamp;

static float vario_low_pass_filter(float input, float dt)
{
    static bool initialized;
    static float output;

    if (!initialized) {
        output = input;
        initialized = true;
        return output;
    }

    const float alpha = dt / (VARIO_LPF_TAU_SEC + dt);
    output += alpha * (input - output);
    return output;
}

static float vario_kalman_filter(float input, float dt)
{
    static bool initialized;
    static float estimate;
    static float estimate_variance;

    if (!initialized) {
        estimate = input;
        estimate_variance = VARIO_KALMAN_MEASUREMENT_NOISE;//насколько фильтр доверяет новому измерению; больше значение — сильнее сглаживание.
        initialized = true;
        return estimate;
    }

    estimate_variance += VARIO_KALMAN_PROCESS_NOISE * dt;//насколько быстро Калмановский фильтр должен следовать изменениям скорости.

    const float kalman_gain =
        estimate_variance /
        (estimate_variance + VARIO_KALMAN_MEASUREMENT_NOISE);
    estimate += kalman_gain * (input - estimate);
    estimate_variance *= 1.0f - kalman_gain;

    return estimate;
}

float calc_vario(void)
{
    const unsigned long timestamp = k_uptime_get();

    if (vario_prev_timestamp == 0) {
        vario_prev_timestamp = timestamp;
        system_state.prew_altitude = system_state.real_altitude;
        system_state.baro_dt = 0.0f;
        return 0.0f;
    }

    float dt = (timestamp - vario_prev_timestamp) * 1e-3f;
    vario_prev_timestamp = timestamp;

    if (dt <= 0.0f) {
        return 0.0f;
    }

    float altitude_delta =
        system_state.real_altitude - system_state.prew_altitude;

    system_state.prew_altitude = system_state.real_altitude;
    system_state.baro_dt = dt;

    const float vario_m_s = altitude_delta / dt;

    switch (VARIO_FILTER_MODE) {
    case 1:
        return vario_low_pass_filter(vario_m_s, dt);
    case 2:
        return vario_kalman_filter(vario_m_s, dt);
    default:
        return vario_m_s;
    }
}

float readAltitudeM(double pressure)
{
    return (1.0f -
            (float)pow(pressure / system_state.sea_level_prs, 0.190284f))
           * 44307.7f;
}

double median_filter(double new_value)
{
    enum { WINDOW_SIZE = 3 };
    static double buffer[WINDOW_SIZE];
    static unsigned int index;
    static unsigned int count;
    double sorted[WINDOW_SIZE];

    buffer[index] = new_value;
    index = (index + 1U) % WINDOW_SIZE;

    if (count < WINDOW_SIZE) {
        count++;
    }

    for (unsigned int i = 0; i < count; i++) {
        sorted[i] = buffer[i];
    }

    for (unsigned int i = 0; i < count; i++) {
        for (unsigned int j = i + 1; j < count; j++) {
            if (sorted[i] > sorted[j]) {
                const double tmp = sorted[i];
                sorted[i] = sorted[j];
                sorted[j] = tmp;
            }
        }
    }
    return sorted[count / 2U];
}

static void bmi270_process_thread(void *a, void *b, void *c)
{
    struct sensor_value acc[3];
    struct sensor_value gyr[3];
    struct sensor_value mag[3];

    float filtered_acc[3] = {0};
    float filtered_gyr[3] = {0};
    float last_mag[3] = {0};

    bool filter_initialized = false;
    bool mag_initialized = false;
    int64_t previous_sample_ms = 0;
    int64_t last_mag_sample_ms = -BMM150_PERIOD_MS;

    while (true) {
        k_sem_take(&bmi270_data_ready, K_FOREVER);

        if (sensor_sample_fetch(dev_bmi270) < 0 ||
            sensor_channel_get(dev_bmi270, SENSOR_CHAN_ACCEL_XYZ, acc) < 0 ||
            sensor_channel_get(dev_bmi270, SENSOR_CHAN_GYRO_XYZ, gyr) < 0) {
            LOG_ERR("BMI270 read failed");
            continue;
        }

        const int64_t now_ms = k_uptime_get();

        /* BMM150 опрашивается реже BMI270; между опросами используется
         * последнее успешно прочитанное значение магнитометра.
         */
        if ((now_ms - last_mag_sample_ms) >= BMM150_PERIOD_MS) {
            last_mag_sample_ms = now_ms;

            if (sensor_sample_fetch(dev_bmm150) >= 0 &&
                sensor_channel_get(dev_bmm150, SENSOR_CHAN_MAGN_XYZ, mag) >= 0) {
                last_mag[0] = sensor_value_to_double(&mag[0]);
                last_mag[1] = sensor_value_to_double(&mag[1]);
                last_mag[2] = sensor_value_to_double(&mag[2]);
                mag_initialized = true;
            } else {
                LOG_WRN("BMM150 read failed");
            }
        }

        if (!mag_initialized) {
            continue;
        }

        const float raw_acc[3] = {
            -sensor_value_to_double(&acc[0]),
            -sensor_value_to_double(&acc[1]),
             sensor_value_to_double(&acc[2]),
        };
        const float raw_gyr[3] = {
             sensor_value_to_double(&gyr[0]),
            -sensor_value_to_double(&gyr[1]),
             sensor_value_to_double(&gyr[2]),
        };

        float dt = 1.0f / BMI270_ODR_HZ;
        if (previous_sample_ms != 0 && now_ms > previous_sample_ms) {
            dt = (now_ms - previous_sample_ms) * 0.001f;
        }
        previous_sample_ms = now_ms;

        /* Программный НЧ-фильтр первого порядка. */
        const float alpha =
            1.0f - expf(-2.0f * (float)M_PI *
                        IMU_FILTER_CUTOFF_HZ * dt);

        for (int i = 0; i < 3; i++) {
            if (!filter_initialized) {
                filtered_acc[i] = raw_acc[i];
                filtered_gyr[i] = raw_gyr[i];
            } else {
                filtered_acc[i] += alpha * (raw_acc[i] - filtered_acc[i]);
                filtered_gyr[i] += alpha * (raw_gyr[i] - filtered_gyr[i]);
            }
        }
        filter_initialized = true;

        const float mx =  last_mag[1] - device_settings.mag_offsets[0];
        const float my = -last_mag[0] - device_settings.mag_offsets[1];
        const float mz =  last_mag[2] - device_settings.mag_offsets[2];

        /*
         * Единицы sensor API и ожидаемые единицы вашей реализации Madgwick
         * должны совпадать. Здесь сохранены преобразования осей из исходного кода.
         */
        // madgwick_9axis_update(filtered_gyr[0], filtered_gyr[1],
        //                       filtered_gyr[2], filtered_acc[0],
        //                       filtered_acc[1], filtered_acc[2], mx, my, mz);
    }
}

static void bmp390_process_thread(void *a, void *b, void *c)
{
    struct sensor_value pressure;
    struct sensor_value temperature;

    while (true) {
        k_sem_take(&bmp390_data_ready, K_FOREVER);

        if (sensor_sample_fetch(dev_bmp390) < 0 ||
            sensor_channel_get(dev_bmp390, SENSOR_CHAN_PRESS, &pressure) < 0 ||
            sensor_channel_get(dev_bmp390, SENSOR_CHAN_AMBIENT_TEMP,
                               &temperature) < 0) {
            LOG_ERR("BMP390 read failed");
            continue;
        }

        /* SENSOR_CHAN_PRESS в Zephyr выражается в kPa; состояние хранит Pa. */
        const double pressure_pa =
            sensor_value_to_double(&pressure) * 1000.0;

        system_state.pressure_sensor_ambient_temp =
            (int32_t)(sensor_value_to_double(&temperature) * 1000.0);
        system_state.pressure_sensor_press = median_filter(pressure_pa);

        if (system_state.sea_level_prs > 0.0) {
            system_state.real_altitude =
                readAltitudeM(system_state.pressure_sensor_press);
            system_state.curent_vario = calc_vario();
        }
    }
}

int imu_10dof_init(void)
{
    if (!device_is_ready(dev_bmp390) ||
        !device_is_ready(dev_bmi270) ||
        !device_is_ready(dev_bmm150)) {
        LOG_ERR("One or more sensors are not ready");
        return -ENODEV;
    }

    int ret = bmi270_set_rate(dev_bmi270, BMI270_ODR_HZ);
    if (ret < 0) {
        return ret;
    }

    const struct sensor_trigger data_ready = {
        .type = SENSOR_TRIG_DATA_READY,
        .chan = SENSOR_CHAN_ALL,
    };

    ret = sensor_trigger_set(dev_bmi270, &data_ready,
                             bmi270_trigger_handler);
    if (ret < 0) {
        LOG_ERR("BMI270 trigger setup failed: %d", ret);
        return ret;
    }

    ret = sensor_trigger_set(dev_bmp390, &data_ready,
                             bmp390_trigger_handler);
    if (ret < 0) {
        LOG_ERR("BMP390 trigger setup failed: %d", ret);
        return ret;
    }

    LOG_INF("BMI270 configured for %d Hz; BMI270/BMP390 triggers enabled",
            BMI270_ODR_HZ);
    return 0;
}