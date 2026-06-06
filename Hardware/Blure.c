#include "stm32f10x.h"
#include "USART.h"
#include "stdio.h"
#include "Delay.h"
#include "string.h"
#include "stdarg.h"

#define USART2_BUF_SIZE 80

extern uint8_t usart2_buf[USART2_BUF_SIZE];
extern uint8_t usart2_cnt;

uint8_t usart2_prn = 0;

void blure_clear(void)
{
    uint8_t i;

    for (i = 0; i < USART2_BUF_SIZE; i++)
    {
        usart2_buf[i] = 0;
    }

    usart2_cnt = 0;
    usart2_prn = 0;
}

_Bool blure_wait_recive(void)
{
    if (usart2_cnt == 0)
    {
        return 1;
    }

    if (usart2_cnt == usart2_prn)
    {
        return 0;
    }

    usart2_prn = usart2_cnt;

    return 1;
}

_Bool blure_send_cmd(char *cmd, char *res)
{
    unsigned char timeOut;

    timeOut = 200;

    blure_clear();

    USART_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

    while (timeOut--)
    {
        if (blure_wait_recive() == 0)
        {
            if (strstr((const char *)usart2_buf, res) != NULL)
            {
                return 0;
            }
        }

        Delay_ms(10);
    }

    return 1;
}

_Bool blure_send_data(char *res, char *fmt, ...)
{
    unsigned char timeCon;
    unsigned char USART_Printf_Buf[256];
    unsigned char *pStr;
    va_list ap;

    timeCon = 200;
    pStr = USART_Printf_Buf;

    blure_clear();

    va_start(ap, fmt);
    vsnprintf((char *)USART_Printf_Buf, sizeof(USART_Printf_Buf), fmt, ap);
    va_end(ap);

    while (*pStr != 0)
    {
        USART_SendData(USART2, *pStr++);
        while (USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);
    }

    while (timeCon--)
    {
        if (blure_wait_recive() == 0)
        {
            if (strstr((const char *)usart2_buf, res) != NULL)
            {
                return 0;
            }
        }

        Delay_ms(10);
    }

    return 1;
}
