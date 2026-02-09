#include "include/driver_led.h"
#include "system/timer.h" // 定时器相关头文件
#include "driver/device/gpio.h" // gpio相关头文件

// 定义定时器完成一组LED扫描的间隔时间
static uint32_t LED_Scan_Time = 2; // 单位:ms
// 定义变量存放定时器id
static int16_t Timer_ID = -1;  // 默认-1
// 定义轮替LED灯组序号
static uint32_t LED_Group_Sign = 1; // 默认为第一组LED
// 定义数组存放设置的LED灯组显示数字
uint8_t LED_Disp_Buf[6] = "----0";  // 0-3表示显示的数字 4表示是否显示中间的冒号 0-不显示 1-显示


/**
* @brief 设置LED灯组片选引脚电平
*
* @param int pin_a6     1，输出1,  0，输出0
* @param int pin_a7     1，输出1,  0，输出0
* @param int pin_a8     1，输出1,  0，输出0
* @param int pin_a9     1，输出1,  0，输出0
* @param int pin_a10    1，输出1,  0，输出0
* @param int pin_c6     1，输出1,  0，输出0
* @param int pin_c10    1，输出1,  0，输出0
*
*
*/
void Driver_LED_CS_Pin(int pin_a6, int pin_a7, int pin_a8, int pin_a9, int pin_a10, int pin_c6, int pin_c10)
{
    gpio_direction_output(IO_PORTA_06, pin_a6);
    gpio_direction_output(IO_PORTA_07, pin_a7);
    gpio_direction_output(IO_PORTA_08, pin_a8);
    gpio_direction_output(IO_PORTA_09, pin_a9);
    gpio_direction_output(IO_PORTA_10, pin_a10);
    gpio_direction_output(IO_PORTC_06, pin_c6);
    gpio_direction_output(IO_PORTC_10, pin_c10);
}


/**
* @brief 用户定时器回调函数(LED灯组扫描逻辑实现)
*
*/
static void Driver_LED_Scan(void *priv)
{
    // 先全部关断
    for(uint8_t i = 0; i < 5; i++)
    {
        gpio_direction_output(IO_GROUP_NUM * 2 + i + 1, 1);
    }
    Driver_LED_CS_Pin(0, 0, 0, 0, 0, 0, 0);
    // 设置段选引脚，开启LED灯组 - 低电平有效
    // 段选引脚分别为 PC1 - PC5 这5个引脚，可映射灯组序号规律性变化
    gpio_direction_output(IO_GROUP_NUM * 2 + LED_Group_Sign, 0);

    // 设置该组的片选 - 高电平有效
    // 判断处于第五组冒号组时是否展示冒号
    if(LED_Group_Sign == 5)
    {
        if(LED_Disp_Buf[LED_Group_Sign - 1] == '0')
        {
            // 不展示冒号 段选引脚直接全部拉低即可
            Driver_LED_CS_Pin(0, 0, 0, 0, 0, 0, 0);
        }
        else
        {
            // 展示冒号 PA6 PC6 PC10拉高即可
            Driver_LED_CS_Pin(1, 0, 0, 0, 0, 1, 1);
        }
    }
    else
    {
        // 正常数字显示的灯组, 根据实际显示内容设置灯组电平
        switch(LED_Disp_Buf[LED_Group_Sign - 1])
        {
            case '0': Driver_LED_CS_Pin(1, 1, 1, 1, 1, 1, 0);break;
            case '1': Driver_LED_CS_Pin(0, 1, 1, 0, 0, 0, 0);break;
            case '2': Driver_LED_CS_Pin(1, 1, 0, 1, 1, 0, 1);break;
            case '3': Driver_LED_CS_Pin(1, 1, 1, 1, 0, 0, 1);break;
            case '4': Driver_LED_CS_Pin(0, 1, 1, 0, 0, 1, 1);break;
            case '5': Driver_LED_CS_Pin(1, 0, 1, 1, 0, 1, 1);break;
            case '6': Driver_LED_CS_Pin(1, 0, 1, 1, 1, 1, 1);break;
            case '7': Driver_LED_CS_Pin(1, 1, 1, 0, 0, 0, 0);break;
            case '8': Driver_LED_CS_Pin(1, 1, 1, 1, 1, 1, 1);break;
            case '9': Driver_LED_CS_Pin(1, 1, 1, 1, 0, 1, 1);break;
            case '-': Driver_LED_CS_Pin(0, 0, 0, 0, 0, 0, 0);break;

            default: Driver_LED_CS_Pin(0, 0, 0, 0, 0, 0, 0);break;
        }
    }
    // 适当延时保持亮度
    delay_us(1000); // 1ms

    // 清除段选引脚，关闭当前LED灯组
    gpio_direction_output(IO_GROUP_NUM * 2 + LED_Group_Sign, 1);

    // 轮替下一个LED灯组
    LED_Group_Sign++;
    if(LED_Group_Sign > 5)
    {
        LED_Group_Sign = 1; // 轮转5次再次回到第一组，循环往复
    }
}

/**
* @brief LED灯组初始化
*
*/
void Driver_LED_Init(void)
{
    // 初始化LED灯组，默认全部关断
    for(uint8_t i = 0; i < 5; i++)
    {
        gpio_direction_output(IO_GROUP_NUM * 2 + i + 1, 1);
    }
    Driver_LED_CS_Pin(0,0,0,0,0,0,0);
    // LED灯组初始化，主要是定时器中轮询LED闪烁
    // 需要添加一个用户定时器 => 用于轮询LED灯组闪烁代码
    // u16 usr_timer_add(void *priv, void (*func)(void *priv), u32 msec, u8 priority);
    Timer_ID = usr_timer_add(NULL, Driver_LED_Scan, LED_Scan_Time, 1);
}

/**
* @brief LED灯组反初始化函数(删除定时器)
*
*/
void Driver_LED_DeInit(void)
{
    // 删除用户定时器ID的定时器
    if(Timer_ID != -1) // 说明当前存在用户定时器
    {
        usr_timer_del(Timer_ID);
    }
}


