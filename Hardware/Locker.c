#include "stm32f10x.h"
#include "OLED.h"
#include "AD.h"

uint8_t Get_Circle_X(void)
{
    uint16_t ad;
    uint16_t x;

    ad = AD_GetValue(5);
    x = ad * 64 / 4095 + 32;

    if (x > 127)
    {
        x = 127;
    }

    return (uint8_t)x;
}

uint8_t Get_Circle_Y(void)
{
    uint16_t ad;
    uint16_t y;

    ad = AD_GetValue(6);
    y = 64 - ad * 64 / 4095;

    if (y > 63)
    {
        y = 63;
    }

    return (uint8_t)y;
}

uint8_t Get_Circle_R(void)
{
    uint16_t key;

    key = AD_GetValue(1);

    if (key > 3900)
    {
        return 8;
    }

    return 5;
}

void show_Locker_page(uint8_t Circle_X, uint8_t Circle_Y, uint8_t Circle_R)
{
    OLED_DrawCircle(64, 32, 24, OLED_UNFILLED);
    OLED_DrawLine(64, 18, 64, 55);
    OLED_DrawLine(24, 32, 104, 32);
    OLED_DrawCircle(Circle_X, Circle_Y, Circle_R, OLED_FILLED);
}
