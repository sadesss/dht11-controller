#ifndef DISPLAY_H
#define DISPLAY_H

#include "lcd.h"
#include "sensors.h"

typedef enum {
    SCREEN_DHT = 0,
    SCREEN_BME,
    SCREEN_PRESSURE,
    SCREEN_MAX
} ScreenState;

/*
 * @brief  Инициализация модуля дисплея.
 */
void Display_Init(LCD1602 *scr);

/*
 * @brief  Показ приветственного текста при старте.
 */
void Display_ShowWelcome(void);

/**
 * @brief  Показать набор данных в зависимости от экрана.
 */
void Display_ShowData(const SensorData *data, ScreenState screen);

#endif // DISPLAY_H
