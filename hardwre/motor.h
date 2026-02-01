#ifndef HARDWRE_MOTOR_H
#define HARDWRE_MOTOR_H
#include "main.h"
/**
 * @brief 定义电机状态
 */
    #define MOTOR_STOP    0 // 停止
    #define MOTOR_FORWARD 1 // 正转
    #define MOTOR_BACK    2 // 反转

    typedef struct {
    float upper_limit; // 拍打上边界角度 (例如 130度)
    float lower_limit; // 拍打下边界角度 (例如 10度)
    uint8_t enable;    // 是否启用该电机
} Wing_Config_t;
extern Wing_Config_t Wing_Left;  // 左侧翅膀配置
extern Wing_Config_t Wing_Right; // 右侧翅膀配置


/**
 * @brief 控制电机函数声明
 */
void Motor1_Control(uint8_t state);   // 控制电机1 
void Motor2_Control(uint8_t state);   // 控制电机2  
void Motor3_Control(uint8_t state);   // 控制电机3
void Motor4_Control(uint8_t state);   // 控制电机4
void Motor_Control(uint8_t motor_id, uint8_t state); // 通用控制函数
void Wing_Flap_Control(uint8_t motor_id, Wing_Config_t *config); // 翅膀拍打控制函数
void Set_Flight_Mode(uint8_t mode); // 设置飞行模式函数声明
void Flight_Attitude_Control_Loop(void);  // 姿态控制循环函数声明
void Motor_Init(void); // 电机初始化函数声明


#endif    
