#include "Motor_adc.h"
#include "adc.h"
#include "main.h"

// 定义 AD 采样缓冲区，长度为通道数
volatile uint16_t adc_buffer[ADC_CHANNEL_COUNT];

// 保存转换后的角度值
float Motor_Angles[ADC_CHANNEL_COUNT] = {0.0f, 0.0f, 0.0f, 0.0f};

/**
 * @brief 将 ADC 的原始值 (0-4095) 转换为 角度 (0-360)
 * 计算公式: Angle = (ADC_Value / 4096) * 360
 */
static float Convert_ADC_To_Angle(uint16_t adc_val)
{
    const float max_adc = 4096.0f; // 12-bit ADC
    return ((float)adc_val / max_adc) * 360.0f;
}

/**
 * @brief 处理并更新所有电机的角度数据
 *        
 */
void MotorADC_Process(void)
{

    Motor_Angles[1] = Convert_ADC_To_Angle(adc_buffer[0]); // M1
    Motor_Angles[0] = Convert_ADC_To_Angle(adc_buffer[1]); // M2
    Motor_Angles[2] = Convert_ADC_To_Angle(adc_buffer[2]); // M3 
    Motor_Angles[3] = Convert_ADC_To_Angle(adc_buffer[3]); // M4 
}

/**
 * @brief 获取指定电机的当前角度
 * @param motor_id 电机ID (1-4)
 * @return 角度值 (float 0.0 - 360.0)
 */
float Get_Motor_Angle(uint8_t motor_id)
{
    if (motor_id >= 1 && motor_id <= 4)
    {
        return Motor_Angles[motor_id - 1];
    }
    return 0.0f;
}