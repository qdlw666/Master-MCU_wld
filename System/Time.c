#include "stm32f10x.h"

void Time1_Init(uint16_t arr, uint16_t psc)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStructure.TIM_Period = arr;
    TIM_TimeBaseInitStructure.TIM_Prescaler = psc;
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;

    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseInitStructure);

    TIM_ClearFlag(TIM1, TIM_FLAG_Update);
    TIM_InternalClockConfig(TIM1);
    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);

    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_Init(&NVIC_InitStructure);

    TIM_Cmd(TIM1, ENABLE);
}

extern uint16_t key_num_x;
extern uint16_t key_num_y;
extern uint16_t key_num_ok;

uint16_t key_count = 0;

uint8_t circle_state = 0;
uint16_t time_circle = 0;

extern uint8_t cicle_rudic;

void TIM1_UP_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM1, TIM_IT_Update) == SET)
    {
        TIM_ClearITPendingBit(TIM1, TIM_IT_Update);

        if (key_num_x > 3500 || key_num_x < 500 ||
            key_num_y > 3500 || key_num_y < 500 ||
            key_num_ok > 3900)
        {
            key_count++;

            if (key_count > 200)
            {
                key_count = 0;
            }
        }
        else
        {
            key_count = 0;
        }

        if (circle_state == 0)
        {
            time_circle++;
        }
        else
        {
            time_circle--;
        }

        if (time_circle > 0 && time_circle <= 500)
        {
            if (circle_state == 1)
            {
                circle_state = 0;
            }

            cicle_rudic = 1;
        }
        else if (time_circle > 500 && time_circle <= 1000)
        {
            cicle_rudic = 2;
        }
        else if (time_circle > 1000 && time_circle <= 1500)
        {
            cicle_rudic = 3;

            if (time_circle == 1500)
            {
                circle_state = 1;
            }
        }
    }
}
