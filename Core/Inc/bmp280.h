#ifndef BMP280_H
#define BMP280_H

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * Адрес BMP280 по I2C:
 * Обычно:
 *  - 0x76 (SDO к GND)
 *  - 0x77 (SDO к VCC)
 * В HAL нужен адрес << 1.
 */
#define BMP280_I2C_ADDR_0   (0x76 << 1)
#define BMP280_I2C_ADDR_1   (0x77 << 1)

// Регистры BMP280
#define BMP280_REG_ID          0xD0
#define BMP280_REG_RESET       0xE0
#define BMP280_REG_STATUS      0xF3
#define BMP280_REG_CTRL_MEAS   0xF4
#define BMP280_REG_CONFIG      0xF5
#define BMP280_REG_PRESS_MSB   0xF7 // 0xF7..0xF9
#define BMP280_REG_TEMP_MSB    0xFA // 0xFA..0xFC

// Значение ID BMP280
#define BMP280_CHIP_ID         0x58

// Структура для калибровочных коэффициентов и состояния
typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t addr;

    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;

    int32_t  t_fine;
    bool     initialized;
} BMP280_HandleTypeDef;

/**
 * @brief  Инициализация BMP280: чтение калибровочных коэффициентов
 *         и базовая конфигурация.
 * @param  bmp   указатель на структуру
 * @param  hi2c  указатель на I2C-хэндл (I2C2)
 * @param  addr  I2C-адрес (например BMP280_I2C_ADDR_0)
 * @retval true  при успехе, false при ошибке (нет ответа или ID не совпадает)
 */
bool BMP280_Init(BMP280_HandleTypeDef *bmp,
                 I2C_HandleTypeDef *hi2c,
                 uint8_t addr);

/**
 * @brief  Считать температуру и давление из BMP280 в человекочитаемом виде.
 * @param  bmp       указатель на структуру
 * @param  temperature_C  указатель на float, °C
 * @param  pressure_hPa   указатель на float, гПа
 * @retval true      при успешном чтении, false при ошибке
 */
bool BMP280_ReadTemperaturePressure(BMP280_HandleTypeDef *bmp,
                                    float *temperature_C,
                                    float *pressure_hPa);

#endif // BMP280_H
