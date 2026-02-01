#ifndef _MOTOR_ADC_H
#define _MOTOR_ADC_H
#include "main.h"

//声明ADC转换的变量
#define ADC_CHANNEL_COUNT 4
extern volatile uint16_t adc_buffer[ADC_CHANNEL_COUNT];
extern float Motor_Angles[ADC_CHANNEL_COUNT];            // 保存转换后的角度值

//MT6701读取角度函数
void MotorADC_Process(void);                             // 处理并更新电机角度数据
float Get_Motor_Angle(uint8_t motor_id);                 // 获取指定电机的当前角度


#endif