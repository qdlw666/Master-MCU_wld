#include "stm32f10x.h"
#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include "stdarg.h"
#include "USART.h"

#define USART2_BUF_SIZE 80

uint8_t usart2_buf[USART2_BUF_SIZE];
uint8_t usart2_cnt = 0;

void USART2_Init(uint16_t Bau)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    GPIO_InitTypeDef GPIO_StructureInit;

    GPIO_StructureInit.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_StructureInit.GPIO_Pin = GPIO_Pin_2;
    GPIO_StructureInit.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_StructureInit);

    GPIO_StructureInit.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_StructureInit.GPIO_Pin = GPIO_Pin_3;
    GPIO_StructureInit.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_StructureInit);

    USART_InitTypeDef USART_StructureInit;
    USART_StructureInit.USART_BaudRate = Bau;
    USART_StructureInit.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_StructureInit.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_StructureInit.USART_Parity = USART_Parity_No;
    USART_StructureInit.USART_StopBits = USART_StopBits_1;
    USART_StructureInit.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART2, &USART_StructureInit);

    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

    NVIC_InitTypeDef NVIC_StructureInit;
    NVIC_StructureInit.NVIC_IRQChannel = USART2_IRQn;
    NVIC_StructureInit.NVIC_IRQChannelCmd = ENABLE;
    NVIC_StructureInit.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_StructureInit.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_StructureInit);

    USART_Cmd(USART2, ENABLE);
}

void USART_Printf(USART_TypeDef *USARTx, char *fmt, ...)
{
    unsigned char USART_Printf_Buf[256];
    unsigned char *pStr;
    va_list ap;

    pStr = USART_Printf_Buf;

    va_start(ap, fmt);
    vsnprintf((char *)USART_Printf_Buf, sizeof(USART_Printf_Buf), fmt, ap);
    va_end(ap);

    while (*pStr != 0)
    {
        USART_SendData(USARTx, *pStr++);
        while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET);
    }
}

void USART_SendString(USART_TypeDef *USARTx, unsigned char *str, unsigned short len)
{
    unsigned short count;

    for (count = 0; count < len; count++)
    {
        USART_SendData(USARTx, *str++);
        while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET);
    }
}

/*
    主控 USART2 接收蓝牙模块 AT 返回内容。
    
*/
void USART2_IRQHandler(void)
{
    uint8_t rx_data;

    if (USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
    {
        rx_data = USART_ReceiveData(USART2);

        if (usart2_cnt >= USART2_BUF_SIZE - 1)
        {
            usart2_cnt = 0;
        }

        usart2_buf[usart2_cnt++] = rx_data;
        usart2_buf[usart2_cnt] = '\0';

        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
}

void USART2_ClearBuf(void)
{
    uint8_t i;

    for (i = 0; i < USART2_BUF_SIZE; i++)
    {
        usart2_buf[i] = 0;
    }

    usart2_cnt = 0;
}
