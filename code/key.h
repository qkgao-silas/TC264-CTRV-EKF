#ifndef _CODE_key_H_
#define _CODE_key_H_

#include "zf_common_headfile.h"

#define LED1 (P20_9)
#define LED2 (P20_8)
#define LED3 (P21_5)
#define LED4 (P21_4)

// 如下对应板子从上到下按键的引脚
#define KEY1 (P20_6) // back
#define KEY2 (P20_7) // enter
#define KEY3 (P11_2) // up
#define KEY4 (P11_3) // down

#define SWITCH1 (P33_11)
#define SWITCH2 (P33_12)

#define BUZZER_PIN (P33_10)

extern int16 far_speed_stride;
extern uint8 flag_operate_lat;
extern uint8 parameter_index;
extern float error_latitude;
extern float error_longitude;
extern uint8 flag_key1, flag_key2, flag_key3, flag_key4;

extern void key_operate_parameter_index(void);
extern void key_status(void);
extern void key_operation(void);

#endif
