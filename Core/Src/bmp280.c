
#include "bmp280.h"

/* Вспомогательные функции чтения/записи */

static bool bmp280_read_regs(BMP280_HandleTypeDef *bmp,
                             uint8_t reg, uint8_t *data, uint16_t len)
{
    if (HAL_I2C_Mem_Read(bmp->hi2c, bmp->addr,
                         reg, I2C_MEMADD_SIZE_8BIT,
                         data, len, HAL_MAX_DELAY) == HAL_OK) {
        return true;
    }
    return false;
}

static bool bmp280_write_reg(BMP280_HandleTypeDef *bmp,
                             uint8_t reg, uint8_t value)
{
    if (HAL_I2C_Mem_Write(bmp->hi2c, bmp->addr,
                          reg, I2C_MEMADD_SIZE_8BIT,
                          &value, 1, HAL_MAX_DELAY) == HAL_OK) {
        return true;
    }
    return false;
}

/* Чтение коэффициентов калибровки */
static bool bmp280_read_calibration(BMP280_HandleTypeDef *bmp)
{
    uint8_t buf[24];

    // Калибровочные данные начинаются с 0x88, 24 байта
    if (!bmp280_read_regs(bmp, 0x88, buf, 24)) {
        return false;
    }

    bmp->dig_T1 = (uint16_t)(buf[1] << 8 | buf[0]);
    bmp->dig_T2 = (int16_t)(buf[3] << 8 | buf[2]);
    bmp->dig_T3 = (int16_t)(buf[5] << 8 | buf[4]);

    bmp->dig_P1 = (uint16_t)(buf[7] << 8 | buf[6]);
    bmp->dig_P2 = (int16_t)(buf[9] << 8 | buf[8]);
    bmp->dig_P3 = (int16_t)(buf[11] << 8 | buf[10]);
    bmp->dig_P4 = (int16_t)(buf[13] << 8 | buf[12]);
    bmp->dig_P5 = (int16_t)(buf[15] << 8 | buf[14]);
    bmp->dig_P6 = (int16_t)(buf[17] << 8 | buf[16]);
    bmp->dig_P7 = (int16_t)(buf[19] << 8 | buf[18]);
    bmp->dig_P8 = (int16_t)(buf[21] << 8 | buf[20]);
    bmp->dig_P9 = (int16_t)(buf[23] << 8 | buf[22]);

    return true;
}

bool BMP280_Init(BMP280_HandleTypeDef *bmp,
                 I2C_HandleTypeDef *hi2c,
                 uint8_t addr)
{
    bmp->hi2c = hi2c;
    bmp->addr = addr;
    bmp->initialized = false;

    uint8_t id = 0;
    if (!bmp280_read_regs(bmp, BMP280_REG_ID, &id, 1)) {
        return false;
    }

    if (id != 0x58 && id != 0x60) {
        // Можешь тут добавить debug-лог
        //return false;
    }

    // Сброс (по желанию)
    // bmp280_write_reg(bmp, BMP280_REG_RESET, 0xB6);
    // HAL_Delay(10);

    if (!bmp280_read_calibration(bmp)) {
        return false;
    }

    // Конфигурация:
    // ctrl_meas: temp oversampling x1, press oversampling x4, normal mode
    //   osrs_t[7:5]=001, osrs_p[4:2]=011, mode[1:0]=11
    uint8_t ctrl_meas = (1 << 5) | (3 << 2) | 3;
    // config: standby 250ms, filter x4, SPI off
    //   t_sb[7:5]=100, filter[4:2]=010, spi3w_en=0
    uint8_t config = (4 << 5) | (2 << 2);

    if (!bmp280_write_reg(bmp, BMP280_REG_CONFIG, config)) {
        return false;
    }
    if (!bmp280_write_reg(bmp, BMP280_REG_CTRL_MEAS, ctrl_meas)) {
        return false;
    }

    bmp->initialized = true;
    return true;
}

/* Формулы из даташита BMP280 */

static int32_t bmp280_compensate_T_int32(BMP280_HandleTypeDef *bmp, int32_t adc_T)
{
    int32_t var1, var2, T;
    var1 = ((((adc_T >> 3) - ((int32_t)bmp->dig_T1 << 1))) * ((int32_t)bmp->dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)bmp->dig_T1)) *
              ((adc_T >> 4) - ((int32_t)bmp->dig_T1))) >> 12) *
            ((int32_t)bmp->dig_T3)) >> 14;

    bmp->t_fine = var1 + var2;
    T = (bmp->t_fine * 5 + 128) >> 8;
    return T; // в сотых долях °C
}

static uint32_t bmp280_compensate_P_int64(BMP280_HandleTypeDef *bmp, int32_t adc_P)
{
    int64_t var1, var2, p;
    var1 = ((int64_t)bmp->t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)bmp->dig_P6;
    var2 = var2 + ((var1 * (int64_t)bmp->dig_P5) << 17);
    var2 = var2 + (((int64_t)bmp->dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)bmp->dig_P3) >> 8) +
           ((var1 * (int64_t)bmp->dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)bmp->dig_P1) >> 33;

    if (var1 == 0) {
        return 0; // защита от деления на 0
    }

    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)bmp->dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)bmp->dig_P8) * p) >> 19;

    p = ((p + var1 + var2) >> 8) + (((int64_t)bmp->dig_P7) << 4);

    return (uint32_t)p; // в Q24.8 формате (Па * 256)
}

bool BMP280_ReadTemperaturePressure(BMP280_HandleTypeDef *bmp,
                                    float *temperature_C,
                                    float *pressure_hPa)
{
    if (!bmp || !bmp->initialized) return false;

    uint8_t data[6]; // pressure[3] + temp[3]

    if (!bmp280_read_regs(bmp, BMP280_REG_PRESS_MSB, data, 6)) {
        return false;
    }

    // Давление
    int32_t adc_P = (int32_t)((((uint32_t)data[0] << 12) |
                               ((uint32_t)data[1] << 4)  |
                               ((uint32_t)data[2] >> 4)));

    // Температура
    int32_t adc_T = (int32_t)((((uint32_t)data[3] << 12) |
                               ((uint32_t)data[4] << 4)  |
                               ((uint32_t)data[5] >> 4)));

    // Компенсация температуры
    int32_t T = bmp280_compensate_T_int32(bmp, adc_T);
    // Компенсация давления
    uint32_t P = bmp280_compensate_P_int64(bmp, adc_P);

    if (temperature_C) {
        *temperature_C = T / 100.0f;           // из сотых долей °C
    }
    if (pressure_hPa) {
        float pressure_Pa = P / 256.0f;        // из Q24.8
        *pressure_hPa = pressure_Pa / 100.0f;  // Па → гПа
    }

    return true;
}
