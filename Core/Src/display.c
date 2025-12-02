#include "display.h"
#include <stdio.h>
#include <string.h>

static LCD1602 *hlcd = NULL;

static void my_printf16(char *dst, float v)
{
    if (v < -120.0f) {
        strcpy(dst, " ---- ");
        return;
    }
    int whole = (int)v;
    int frac = (int)((v - whole) * 10);
    if (frac < 0) frac = -frac;
    sprintf(dst, "%d.%01d", whole, frac);
}

void Display_Init(LCD1602 *scr)
{
    hlcd = scr;
    initLCD(hlcd);
}

void Display_ShowWelcome(void)
{
    moveXY(hlcd, 0, 0);
    writeStringLCD(hlcd, " Weather node ");
    moveXY(hlcd, 0, 1);
    writeStringLCD(hlcd, " STM32+ESP32  ");
}

static void clear_line(uint8_t y)
{
    moveXY(hlcd, 0, y);
    writeStringLCD(hlcd, "                ");
}

void Display_ShowData(const SensorData *d, ScreenState screen)
{
    char buf[16];

    clear_line(0);
    clear_line(1);

    switch (screen)
    {
    case SCREEN_DHT:
        moveXY(hlcd, 0, 0);
        writeStringLCD(hlcd, "DHT T:");
        my_printf16(buf, d->temp_dht);
        writeStringLCD(hlcd, buf);

        moveXY(hlcd, 0, 1);
        writeStringLCD(hlcd, "DHT H:");
        my_printf16(buf, d->hum_dht);
        writeStringLCD(hlcd, buf);
        break;

    case SCREEN_BME:
        moveXY(hlcd, 0, 0);
        writeStringLCD(hlcd, "BMP T:");
        my_printf16(buf, d->temp_bme);
        writeStringLCD(hlcd, buf);

        moveXY(hlcd, 0, 1);
        writeStringLCD(hlcd, "BMP H: ----");
        break;

    case SCREEN_PRESSURE:
        moveXY(hlcd, 0, 0);
        writeStringLCD(hlcd, "BMP Pressure");

        moveXY(hlcd, 0, 1);
        if (d->press_bme < -120.0f) {
            writeStringLCD(hlcd, " ---- hPa");
        } else {
            int p = (int)d->press_bme;
            sprintf(buf, "%d hPa", p);
            writeStringLCD(hlcd, buf);
        }
        break;

    default:
        break;
    }
}
