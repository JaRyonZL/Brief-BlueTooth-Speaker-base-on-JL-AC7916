#ifndef __DRIVER_LED_H
#define __DRIVER_LED_H

// 引入数据类型头文件
#include "typedef.h"

// 外部声明一下LED灯组显示缓冲区，便于设置灯组展示内容
extern uint8_t LED_Disp_Buf[6];

void Driver_LED_Init(void);
void Driver_LED_CS_Pin(int pin_a6, int pin_a7, int pin_a8, int pin_a9, int pin_a10, int pin_c6, int pin_c10);

#endif // __DRIVER_LED_H
