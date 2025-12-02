#ifndef SENSORS_H
#define SENSORS_H

#include "main.h"
#include "dht11.h"
#include <stdbool.h>

typedef struct {
    float temp_dht;
    float hum_dht;
    float temp_bme;
    float hum_bme;
    float press_bme;
    uint32_t timestamp_ms;
} SensorData;

/*
 * @brief  Инициализация датчиков.
 * @param  hi2c_bme  I2C-хэндл для BME/BMP (I2C2).
 */
void Sensors_Init(I2C_HandleTypeDef *hi2c_bme);

//
// * @brief  Считать все датчики.
// * @param  out   указатель на структуру, куда положить данные.
// * @retval true  если данные корректные, false при ошибке.
// *
// *  В случае частичной ошибки (например, BME не ответил),
// *  соответствующие поля выставляются в -128.0f.
// *//
bool Sensors_ReadAll(SensorData *out);

#endif // SENSORS_H
