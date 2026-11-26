// #ifndef _PERIPHERY_SENSORS_H_
// #define _PERIPHERY_SENSORS_H_

#include <zephyr/drivers/sensor.h>

// void imu_task();
void calibratedAbsoluteDifference(float altitude);
extern struct sensor_value acc[3], gyr[3], mag[3];

// #endif
#ifndef IMU_10DOF_H_
#define IMU_10DOF_H_

#include <zephyr/kernel.h>

/**
 * @brief Структура с выходными данными IMU
 */
typedef struct {
    float roll;          // Крен (градусы)
    float pitch;         // Тангаж (градусы)
    float yaw;           // Курс/Рыскание (градусы, 0..360, отсчет от Сев. магнитного полюса)
    float climb_rate;    // Скороподъемность (м/с)
    float altitude;      // Относительная/абсолютная высота (м)
    float pressure_pa;   // Давление (Па)
    float temperature_c; // Температура (°C)
    bool  is_calibrated; // Флаг готовности калибровки
} imu_output_t;

/**
 * @brief Инициализация IMU 10 DOF
 * @return 0 при успехе, иначе отрицательный код ошибки
 */
int imu_10dof_init(void);

/**
 * @brief Запуск автоматической калибровки гироскопа и акселерометра на месте (Static calibration)
 * @note Плата должна быть неподвижна и лежать горизонтально
 */
void imu_10dof_calibrate_static(void);

/**
 * @brief Чтение текущих обработанных данных IMU
 * @param[out] out Указатель на структуру вывода
 */
void imu_10dof_get_data(imu_output_t *out);

#endif /* IMU_10DOF_H_ */