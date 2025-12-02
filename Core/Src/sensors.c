#include "sensors.h"
#include <string.h>
#include "bmp280.h"

// DHT11 на PA1
static DHT_sensor dht;

// Хэндл BMP280
static BMP280_HandleTypeDef hbmp;
static bool bmp_initialized = false;

void Sensors_Init(I2C_HandleTypeDef *hi2c_bmp)
{
    // ---------- Настройка структуры для DHT11 (PA1) ----------
    dht.DHT_Port        = GPIOA;
    dht.DHT_Pin         = GPIO_PIN_1;
    dht.type            = DHT11;
    dht.pullUp          = GPIO_PULLUP;
    dht.lastHum         = -128.0f;
    dht.lastTemp        = -128.0f;
    dht.lastPollingTime = 0;

    // ---------- Инициализация BMP280 ----------
    bmp_initialized = false;

    if (hi2c_bmp != NULL) {
        // Адрес выбирай по своему модулю: 0x76 или 0x77
        // Если SDO на GND — обычно 0x76.
        if (BMP280_Init(&hbmp, hi2c_bmp, BMP280_I2C_ADDR_0))
        	bmp_initialized = true;
        else {
        	if (BMP280_Init(&hbmp, hi2c_bmp, BMP280_I2C_ADDR_1))
        	        	bmp_initialized = true;
        }
    } else {
        bmp_initialized = false;
    }
}

bool Sensors_ReadAll(SensorData *out)
{
    if (out == NULL) return false;

    bool ok = true;
    memset(out, 0, sizeof(SensorData));

    // ---------- Чтение DHT11 ----------
    DHT_data d = DHT_getData(&dht);
    if (d.hum != -128.0f && d.temp != -128.0f) {
        out->temp_dht = d.temp;
        out->hum_dht  = d.hum;
    } else {
        out->temp_dht = -128.0f;
        out->hum_dht  = -128.0f;
        ok = false;
    }

    // ---------- Чтение BMP280 ----------
    float t = -128.0f;
    float p = -128.0f;

    if (bmp_initialized) {
        if (BMP280_ReadTemperaturePressure(&hbmp, &t, &p)) {
            out->temp_bme  = t;        // тут "bme" по названию структуры, но реально BMP280
            out->hum_bme   = -128.0f;  // у BMP280 НЕТ влажности
            out->press_bme = p;
        } else {
            out->temp_bme  = -128.0f;
            out->hum_bme   = -128.0f;
            out->press_bme = -128.0f;
            ok = false;
        }
    } else {
        out->temp_bme  = -128.0f;
        out->hum_bme   = -128.0f;
        out->press_bme = -128.0f;
        ok = false;
    }

    out->timestamp_ms = HAL_GetTick();
    return ok;
}
