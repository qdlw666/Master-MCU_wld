#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "AD.h"
#include "USART.h"
#include "stdio.h"
#include "string.h"
#include "Time.h"
#include "Locker.h"
#include "Blure.h"


uint16_t key_num_x = 0;
uint16_t key_num_y = 0;
uint16_t key_num_ok = 0;

uint8_t cicle_rudic = 1;
uint8_t control_mode1 = 0;


extern uint16_t key_count;

/* Locker.c 中的函数 */
extern uint8_t Get_Circle_X(void);
extern uint8_t Get_Circle_Y(void);
extern uint8_t Get_Circle_R(void);
extern void show_Locker_page(uint8_t Circle_X, uint8_t Circle_Y, uint8_t Circle_R);

/* Blure.c 中的函数 */
extern void blure_clear(void);
extern _Bool blure_send_cmd(char *cmd, char *res);
extern _Bool blure_send_data(char *res, char *fmt, ...);


extern void Time1_Init(uint16_t arr, uint16_t psc);

/* 摇杆 ADC 通道 */
#define JOY_X_CH       ADC_Channel_5
#define JOY_Y_CH       ADC_Channel_6
#define JOY_OK_CH      ADC_Channel_1

/* 摇杆阈值 */
#define JOY_LOW        500
#define JOY_HIGH       3500
#define OK_HIGH        3900

/* 菜单按键事件 */
#define KEY_NONE       0
#define KEY_UP         1
#define KEY_DOWN       2
#define KEY_LEFT       3
#define KEY_RIGHT      4
#define KEY_OK         5

char send_data_buf[80];

uint8_t main_menu_index = 0;
uint8_t bt_menu_index = 0;

uint16_t AD_GetAverage(uint8_t channel, uint8_t times)
{
    uint8_t i;
    uint32_t sum;

    sum = 0;

    for (i = 0; i < times; i++)
    {
        sum += AD_GetValue(channel);
        Delay_ms(1);
    }

    return (uint16_t)(sum / times);
}

void Read_Joystick(void)
{
    key_num_x = AD_GetAverage(JOY_X_CH, 4);
    key_num_y = AD_GetAverage(JOY_Y_CH, 4);
    key_num_ok = AD_GetAverage(JOY_OK_CH, 4);
}

/* 一次性菜单事件，避免菜单连续乱跳 */
uint8_t Get_Key_Event(void)
{
    static uint8_t key_lock = 0;
    uint8_t key;

    key = KEY_NONE;

    Read_Joystick();

    if (key_lock == 0)
    {
        if (key_num_y > JOY_HIGH && key_count < 10)
        {
            key = KEY_UP;
            key_lock = 1;
        }
        else if (key_num_y < JOY_LOW && key_count < 10)
        {
            key = KEY_DOWN;
            key_lock = 1;
        }
        else if (key_num_x < JOY_LOW && key_count < 10)
        {
            key = KEY_LEFT;
            key_lock = 1;
        }
        else if (key_num_x > JOY_HIGH && key_count < 10)
        {
            key = KEY_RIGHT;
            key_lock = 1;
        }
        else if (key_num_ok > OK_HIGH && key_count < 10)
        {
            key = KEY_OK;
            key_lock = 1;
        }
    }

    if (key_num_x > JOY_LOW && key_num_x < JOY_HIGH &&
        key_num_y > JOY_LOW && key_num_y < JOY_HIGH &&
        key_num_ok < OK_HIGH)
    {
        key_lock = 0;
    }

    return key;
}

void OLED_ShowTitle(char *title)
{
    OLED_ShowString(18, 0, title, OLED_8X16);
    OLED_DrawLine(0, 17, 127, 17);
}

void Show_Main_Menu(void)
{
    OLED_Clear();

    OLED_ShowTitle("Gimbal Control");

    OLED_ShowString(28, 24, "Joystick Ctrl", OLED_8X16);
    OLED_ShowString(28, 44, "Bluetooth Set", OLED_8X16);

    if (main_menu_index == 0)
    {
        OLED_DrawCircle(13, 32, cicle_rudic, OLED_FILLED);
    }
    else
    {
        OLED_DrawCircle(13, 52, cicle_rudic, OLED_FILLED);
    }

    OLED_Update();
}

void Send_Joystick_Data(void)
{
    /*
        主控发送给被控的数据格式：

        {X:1234/Y:2345/OK:0/Mode1:1}

        被控 USART.c 按这个格式解析。
    */
    sprintf(send_data_buf,
            "{X:%d/Y:%d/OK:%d/Mode1:%d}\r\n",
            key_num_x,
            key_num_y,
            key_num_ok,
            control_mode1);

    USART_Printf(USART2, send_data_buf);
}

void Show_Joystick_Page(void)
{
    uint8_t cx;
    uint8_t cy;
    uint8_t cr;

    OLED_Clear();

    OLED_ShowString(18, 0, "Joystick Mode", OLED_8X16);

    cx = Get_Circle_X();
    cy = Get_Circle_Y();
    cr = Get_Circle_R();

    show_Locker_page(cx, cy, cr);

    OLED_ShowString(0, 56, "OK Back", OLED_6X8);

    OLED_Update();
}

void Joystick_Control_Page(void)
{
    control_mode1 = 1;

    Delay_ms(200);

    while (1)
    {
        Read_Joystick();

        Send_Joystick_Data();

        Show_Joystick_Page();

        if (key_num_ok > OK_HIGH)
        {
            Delay_ms(300);
            control_mode1 = 0;
            break;
        }

        Delay_ms(20);
    }
}

void Show_BT_Menu(void)
{
    OLED_Clear();

    OLED_ShowTitle("Bluetooth Set");

    OLED_ShowString(20, 20, "1.Query Addr", OLED_6X8);
    OLED_ShowString(20, 28, "2.Role Slave", OLED_6X8);
    OLED_ShowString(20, 36, "3.Role Master", OLED_6X8);
    OLED_ShowString(20, 44, "4.Baud 57600", OLED_6X8);
    OLED_ShowString(20, 52, "5.PSWD 1234", OLED_6X8);

    OLED_DrawCircle(8, 24 + bt_menu_index * 8, 2, OLED_FILLED);

    OLED_Update();
}

void Show_Message(char *msg)
{
    OLED_Clear();
    OLED_ShowString(18, 20, msg, OLED_8X16);
    OLED_Update();
    Delay_ms(800);
}

void Send_BT_Command(uint8_t index)
{
    _Bool ret;

    blure_clear();

    switch (index)
    {
        case 0:
            ret = blure_send_cmd("AT+ADDR?\r\n", "OK");
            if (ret == 0)
            {
                Show_Message("ADDR OK");
            }
            else
            {
                Show_Message("ADDR Fail");
            }
            break;

        case 1:
            ret = blure_send_cmd("AT+ROLE=0\r\n", "OK");
            if (ret == 0)
            {
                Show_Message("Slave OK");
            }
            else
            {
                Show_Message("Slave Fail");
            }
            break;

        case 2:
            ret = blure_send_cmd("AT+ROLE=1\r\n", "OK");
            if (ret == 0)
            {
                Show_Message("Master OK");
            }
            else
            {
                Show_Message("Master Fail");
            }
            break;

        case 3:
            ret = blure_send_cmd("AT+UART=57600,0,0\r\n", "OK");
            if (ret == 0)
            {
                Show_Message("Baud OK");
            }
            else
            {
                Show_Message("Baud Fail");
            }
            break;

        case 4:
            ret = blure_send_cmd("AT+PSWD=1234\r\n", "OK");
            if (ret == 0)
            {
                Show_Message("PSWD OK");
            }
            else
            {
                Show_Message("PSWD Fail");
            }
            break;

        default:
            break;
    }
}

void Bluetooth_Set_Page(void)
{
    uint8_t key;

    Delay_ms(200);

    while (1)
    {
        key = Get_Key_Event();

        Show_BT_Menu();

        if (key == KEY_DOWN)
        {
            bt_menu_index++;

            if (bt_menu_index > 4)
            {
                bt_menu_index = 0;
            }
        }
        else if (key == KEY_UP)
        {
            if (bt_menu_index == 0)
            {
                bt_menu_index = 4;
            }
            else
            {
                bt_menu_index--;
            }
        }
        else if (key == KEY_RIGHT || key == KEY_OK)
        {
            Send_BT_Command(bt_menu_index);
        }
        else if (key == KEY_LEFT)
        {
            Delay_ms(200);
            break;
        }

        Delay_ms(40);
    }
}

int main(void)
{
    uint8_t key;

    OLED_Init();
    AD_Init();
    USART2_Init(57600);

    /*
        1ms 定时中断：
        72MHz 下 arr=1000-1, psc=72-1
    */
    Time1_Init(1000 - 1, 72 - 1);

    Delay_ms(300);

    while (1)
    {
        key = Get_Key_Event();

        Show_Main_Menu();

        if (key == KEY_DOWN)
        {
            main_menu_index++;

            if (main_menu_index > 1)
            {
                main_menu_index = 0;
            }
        }
        else if (key == KEY_UP)
        {
            if (main_menu_index == 0)
            {
                main_menu_index = 1;
            }
            else
            {
                main_menu_index--;
            }
        }
        else if (key == KEY_RIGHT || key == KEY_OK)
        {
            if (main_menu_index == 0)
            {
                Joystick_Control_Page();
            }
            else
            {
                Bluetooth_Set_Page();
            }
        }

        Delay_ms(40);
    }
}
