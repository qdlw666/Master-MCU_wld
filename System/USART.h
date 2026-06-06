#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

void USART2_Init(uint16_t Bau);
void USART_Printf(USART_TypeDef *USARTx, char *fmt, ...);
void USART_SendString(USART_TypeDef *USARTx, unsigned char *str, unsigned short len);
void USART2_ClearBuf(void);

#endif
