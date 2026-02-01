#include "motor.h"
#include "main.h"  
#include "motor_adc.h"
#include "bmi_user.h"
// 定义电机状态 


Wing_Config_t Wing_Left = {130.0f, 10.0f, 1};  // 左侧翅膀配置
Wing_Config_t Wing_Right = {130.0f, 10.0f, 1}; // 右侧翅膀配置
/**
 * @brief 初始化电机引脚状态 (通常在 main.c 的 MX_GPIO_Init 中已完成初始化，这里确保全部停止)
 */
void Motor_Init(void)
{
    Motor1_Control(MOTOR_STOP);
    Motor2_Control(MOTOR_STOP);
    Motor3_Control(MOTOR_STOP);
    Motor4_Control(MOTOR_STOP);
}

/**
 * @brief 控制电机1 (M1: PA15, PB3)
 * @param state 0:停止, 1:正转, 2:反转
 */
void Motor1_Control(uint8_t state)
{
    if (state == MOTOR_FORWARD)
    {
        HAL_GPIO_WritePin(PWM_M1_1_GPIO_Port, PWM_M1_1_Pin, GPIO_PIN_SET);   // High
        HAL_GPIO_WritePin(PWM_M1_2_GPIO_Port, PWM_M1_2_Pin, GPIO_PIN_RESET); // Low
    }
    else if (state == MOTOR_BACK)
    {
        HAL_GPIO_WritePin(PWM_M1_1_GPIO_Port, PWM_M1_1_Pin, GPIO_PIN_RESET); // Low
        HAL_GPIO_WritePin(PWM_M1_2_GPIO_Port, PWM_M1_2_Pin, GPIO_PIN_SET);   // High
    }
    else // MOTOR_STOP
    {
        HAL_GPIO_WritePin(PWM_M1_1_GPIO_Port, PWM_M1_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PWM_M1_2_GPIO_Port, PWM_M1_2_Pin, GPIO_PIN_RESET);
    }
}

/**
 * @brief 控制电机2 (M2: PB5, PB4)
 * @param state 0:停止, 1:正转, 2:反转
 */
void Motor2_Control(uint8_t state)
{
    if (state == MOTOR_FORWARD)
    {
        HAL_GPIO_WritePin(PWM_M2_1_GPIO_Port, PWM_M2_1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(PWM_M2_2_GPIO_Port, PWM_M2_2_Pin, GPIO_PIN_RESET);
    }
    else if (state == MOTOR_BACK)
    {
        HAL_GPIO_WritePin(PWM_M2_1_GPIO_Port, PWM_M2_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PWM_M2_2_GPIO_Port, PWM_M2_2_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(PWM_M2_1_GPIO_Port, PWM_M2_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PWM_M2_2_GPIO_Port, PWM_M2_2_Pin, GPIO_PIN_RESET);
    }
}

/**
 * @brief 控制电机3 (M3: PB0, PB1)
 * @param state 0:停止, 1:正转, 2:反转
 */
void Motor3_Control(uint8_t state)
{
    if (state == MOTOR_FORWARD)
    {
        HAL_GPIO_WritePin(PWM_M3_1_GPIO_Port, PWM_M3_1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(PWM_M3_2_GPIO_Port, PWM_M3_2_Pin, GPIO_PIN_RESET);
    }
    else if (state == MOTOR_BACK)
    {
        HAL_GPIO_WritePin(PWM_M3_1_GPIO_Port, PWM_M3_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PWM_M3_2_GPIO_Port, PWM_M3_2_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(PWM_M3_1_GPIO_Port, PWM_M3_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PWM_M3_2_GPIO_Port, PWM_M3_2_Pin, GPIO_PIN_RESET);
    }
}

/**
 * @brief 控制电机4 (M4: PA3, PA2)
 * @param state 0:停止, 1:正转, 2:反转
 */
void Motor4_Control(uint8_t state)
{
    if (state == MOTOR_FORWARD)
    {
        HAL_GPIO_WritePin(PWM_M4_1_GPIO_Port, PWM_M4_1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(PWM_M4_2_GPIO_Port, PWM_M4_2_Pin, GPIO_PIN_RESET);
    }
    else if (state == MOTOR_BACK)
    {
        HAL_GPIO_WritePin(PWM_M4_1_GPIO_Port, PWM_M4_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PWM_M4_2_GPIO_Port, PWM_M4_2_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(PWM_M4_1_GPIO_Port, PWM_M4_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PWM_M4_2_GPIO_Port, PWM_M4_2_Pin, GPIO_PIN_RESET);
    }
}
void Motor_Control(uint8_t motor_id, uint8_t state)
{
    switch(motor_id)
    {
        case 1:
            Motor1_Control(state);
            break;
        case 2:
            Motor2_Control(state);
            break;
        case 3:
            Motor3_Control(state);
            break;
        case 4:
            Motor4_Control(state);
            break;
        default:
            // 无效电机ID，执行停止操作
            Motor1_Control(MOTOR_STOP);
            Motor2_Control(MOTOR_STOP);
            Motor3_Control(MOTOR_STOP);
            Motor4_Control(MOTOR_STOP);
            break;
    }
}

/**
 * @brief 单个翅膀拍打控制逻辑
 * @param motor_id 电机ID
 * @param config 该翅膀的配置参数
 */
void Wing_Flap_Control(uint8_t motor_id, Wing_Config_t *config)
{
    if (!config->enable) {
        Motor_Control(motor_id, MOTOR_STOP);
        return;
    }

    float angle = Get_Motor_Angle(motor_id);

    // 简单的往复运动逻辑
    if (angle >= config->upper_limit)
    {
        Motor_Control(motor_id, MOTOR_BACK); // 向下拍/收翅
    }
    else if (angle <= config->lower_limit)
    {
        Motor_Control(motor_id, MOTOR_FORWARD); // 向上拍/展翅
    }
}

/**
 * @brief 设置飞行模式
 * @param mode 0:直线, 1:左转/掉头, 2:右转/掉头
 */
void Set_Flight_Mode(uint8_t mode)
{
    switch(mode)
    {
        case 0: // 直线飞行 (Straight)
            // 左右幅度一致，全幅度
            Wing_Left.upper_limit = 130.0f;
            Wing_Left.lower_limit = 10.0f;
            Wing_Right.upper_limit = 130.0f;
            Wing_Right.lower_limit = 10.0f;
            break;

        case 1: // 向左掉头 (Turn Left)
            // 右侧全幅度大力拍打，左侧限制幅度(或停止)产生差速
            Wing_Right.upper_limit = 130.0f; 
            Wing_Right.lower_limit = 10.0f;  

            // 左侧减小幅度 
            Wing_Left.upper_limit = 80.0f;
            Wing_Left.lower_limit = 40.0f; 
            break;

        case 2: // 向右掉头 (Turn Right)
            // 左侧全幅度
            Wing_Left.upper_limit = 130.0f;
            Wing_Left.lower_limit = 10.0f;

            // 右侧减小幅度
            Wing_Right.upper_limit = 80.0f;
            Wing_Right.lower_limit = 40.0f;
            break;
    }
}





// 定义目标姿态 (通常由遥控器设定，默认为水平)
float target_roll = 0.0f;
float target_pitch = 0.0f; // 稍微仰头可能有助于飞行，例如 10度

// 翅膀的基础拍打幅度
#define BASE_UPPER 130.0f
#define BASE_LOWER 10.0f

// 姿态修正的增益 (PID中的 P参数，需要调试)
#define ROLL_GAIN 1.0f  
#define PITCH_GAIN 1.0f

// 左转/右转标志位 (0:直线, 1:左转, 2:右转)
uint8_t flight_mode = 0; 

/**
 * @brief 根据姿态计算四个翅膀的拍打幅度
 *      
 */
void Flight_Attitude_Control_Loop(void)
{
    // 2. 计算误差
    float roll_err = target_roll - roll;
    float pitch_err = target_pitch - pitch;

    // 3. 计算修正量kp*err
    // Roll修正：如果在向右倾斜 (roll > 0)，需要增加右侧升力，减小左侧升力
    float roll_adjust = roll_err * ROLL_GAIN; 
    
    // 这里简化模型：Pitch主要影响整体幅度中心或不做处理
    float pitch_adjust = pitch_err * PITCH_GAIN;

    // 4. 应用到左右翅膀
    // 基础策略：增加幅度 = 增加升力
    
    // 左侧翅膀目标幅度
    float left_upper = BASE_UPPER - roll_adjust; 
    float left_lower = BASE_LOWER + roll_adjust;
    // 右侧翅膀目标幅度
    float right_upper = BASE_UPPER + roll_adjust; 
    float right_lower = BASE_LOWER - roll_adjust;

    // 5. 叠加转向指令 (优先级最高)
    if (flight_mode == 1) // 强制左转
    {
        left_upper -= 20.0f; // 显著减小左侧幅度
        left_lower += 20.0f;
        right_upper = BASE_UPPER; // 右侧全开
        right_lower = BASE_LOWER;
    }
    else if (flight_mode == 2) // 强制右转
    {
        right_upper -= 20.0f; // 显著减小右侧幅度
        right_lower += 20.0f;
        left_upper = BASE_UPPER; // 左侧全开
        left_lower = BASE_LOWER;
    }

    // 6. 安全限幅,需要调参
    if(left_upper > 140.0f) left_upper = 140.0f;
    if(left_upper < 50.0f) left_upper = 50.0f;
    if(right_upper > 140.0f) right_upper = 140.0f;
    if(right_upper < 50.0f) right_upper = 50.0f;

    Wing_Left.upper_limit = left_upper;
    Wing_Right.upper_limit = right_upper;

    Wing_Left.lower_limit = left_lower;
    Wing_Right.lower_limit = right_lower;
}
