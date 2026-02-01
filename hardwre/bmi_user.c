#include "main.h"
#include "i2c.h"
#include "bmi270.h"
#include <math.h>
#include "bmi_user.h"
/* I2C 读取函数 */
int8_t bmi2_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    /* intf_ptr 可以用来传递 I2C handle 或者 设备地址，这里直接使用全局 hi2c2 */
    uint16_t dev_addr = *(uint16_t*)intf_ptr;
    
    if (HAL_I2C_Mem_Read(&hi2c2, dev_addr, reg_addr, I2C_MEMADD_SIZE_8BIT, reg_data, len, 100) == HAL_OK)
    {
        return BMI2_OK;
    }
    return BMI2_E_COM_FAIL;
}

/* I2C 写入函数 */
int8_t bmi2_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    uint16_t dev_addr = *(uint16_t*)intf_ptr;

    if (HAL_I2C_Mem_Write(&hi2c2, dev_addr, reg_addr, I2C_MEMADD_SIZE_8BIT, (uint8_t*)reg_data, len, 100) == HAL_OK)
    {
        return BMI2_OK;
    }
    return BMI2_E_COM_FAIL;
}

struct bmi2_dev bmi270_dev;
#define BMI270_I2C_ADDR  (BMI2_I2C_PRIM_ADDR << 1) 

/* 微秒延时定时器句柄 */
TIM_HandleTypeDef htim2_bmi;

/* 初始化微秒延时定时器 (TIM2, 64MHz HCLK) */
void BMI270_Timer_Init(void)
{
    /* 1. 开启 TIM2 时钟 */
    __HAL_RCC_TIM2_CLK_ENABLE();

    /* 2. 配置定时器参数 */
    htim2_bmi.Instance = TIM2;
    htim2_bmi.Init.Prescaler = 64 - 1; /* 64MHz / 64 = 1MHz (1us/tick) */
    htim2_bmi.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2_bmi.Init.Period = 0xFFFFFFFF; /* 32-bit 最大计数值 */
    htim2_bmi.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2_bmi.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    HAL_TIM_Base_Init(&htim2_bmi);
    HAL_TIM_Base_Start(&htim2_bmi);
}

/* 微秒延时函数 */
void bmi2_delay_us(uint32_t period,void *intf_ptr)
{

    uint32_t start_val = TIM2->CNT;
     

    /* 注意：必须使用 uint32_t 进行减法，利用无符号数的回绕特性 */
    while((TIM2->CNT - start_val) < period)
    {
       
        __NOP(); 
    }
}

/* BMI270 初始化函数 */
int8_t BMI270_User_Init(void)
{
    int8_t rslt;

    /* 初始化延时定时器 */
    BMI270_Timer_Init();
    
    /* 1. 关联接口函数 */
    /* 使用静态变量存储地址，因为 intf_ptr 是指针引用 */
    static uint16_t dev_addr = BMI270_I2C_ADDR; 
    
    bmi270_dev.intf_ptr = &dev_addr;
    bmi270_dev.read = bmi2_i2c_read;
    bmi270_dev.write = bmi2_i2c_write;
    bmi270_dev.delay_us = bmi2_delay_us;
    
    /* 指定接口类型为 I2C */
    bmi270_dev.intf = BMI2_I2C_INTF;
    
    /* 指定读取/写入的最大长度 (取决于你的 DMA/FIFO 缓冲区，通常不用改) */
    bmi270_dev.read_write_len = 32; 
    
    /* 配置文件的指针 (必须指定，否则初始化失败) */
    bmi270_dev.config_file_ptr = NULL; // bmi270_init 内部会自动使用默认的 config_file

    /* 2. 初始化传感器 (这会加载固件，耗时约几百毫秒) */
    rslt = bmi270_init(&bmi270_dev);
    if (rslt != BMI2_OK)
    {
        return rslt; // 初始化失败
    }

    /* 3. 配置传感器 (加速度计 + 陀螺仪) */
    struct bmi2_sens_config config[2];
    
    /* 配置加速度计 */
    config[0].type = BMI2_ACCEL;
    config[0].cfg.acc.bwp = BMI2_ACC_NORMAL_AVG4;
    config[0].cfg.acc.odr = BMI2_ACC_ODR_200HZ;
    config[0].cfg.acc.filter_perf = BMI2_PERF_OPT_MODE;
    config[0].cfg.acc.range = BMI2_ACC_RANGE_2G;
    
    /* 配置陀螺仪 */
    config[1].type = BMI2_GYRO;
    config[1].cfg.gyr.filter_perf = BMI2_PERF_OPT_MODE;
    config[1].cfg.gyr.noise_perf = BMI2_POWER_OPT_MODE;
    config[1].cfg.gyr.bwp = BMI2_GYR_NORMAL_MODE;
    config[1].cfg.gyr.odr = BMI2_GYR_ODR_200HZ;
    config[1].cfg.gyr.range = BMI2_GYR_RANGE_2000;
    config[1].cfg.gyr.ois_range = BMI2_GYR_OIS_2000;

    /* 应用配置 */
    rslt = bmi270_set_sensor_config(config, 2, &bmi270_dev);
    bmi2_delay_us(10000, NULL); // 等待配置生效     
    if (rslt != BMI2_OK) return rslt;

    /* 4. 使能传感器 */
    uint8_t sens_list[2] = {BMI2_ACCEL, BMI2_GYRO};
    bmi2_delay_us(10000, NULL); // 等待配置
    rslt = bmi270_sensor_enable(sens_list, 2, &bmi270_dev);
    
    return rslt;
}


#define BMI270_ACC_FACTOR_SI   (0.000598550415f) 
#define BMI270_GYR_FACTOR_SI   (0.001065264436f) 

/**
 * @brief 读取传感器数据并转换为国际单位制 (SI)
 * @param[out] acc_mps2  输出加速度数组 (x, y, z)，单位：m/s²
 * @param[out] gyr_rads  输出角速度数组 (x, y, z)，单位：rad/s
 * @return 0 为成功 (BMI2_OK)
 */
int8_t BMI270_Get_SI_Data(float acc_mps2[3], float gyr_rads[3])
{
    int8_t rslt;
    struct bmi2_sens_data sensor_data = {0};

    /* 读取原始数据 */
    rslt = bmi2_get_sensor_data(&sensor_data, &bmi270_dev);

    if (rslt == BMI2_OK)
    {
        /* 转换加速度 (m/s²) */
        if (acc_mps2 != NULL)
        {
            acc_mps2[0] = sensor_data.acc.x * BMI270_ACC_FACTOR_SI;
            acc_mps2[1] = sensor_data.acc.y * BMI270_ACC_FACTOR_SI;
            acc_mps2[2] = sensor_data.acc.z * BMI270_ACC_FACTOR_SI;
        }

        /* 转换角速度 (rad/s) */
        if (gyr_rads != NULL)
        {
            gyr_rads[0] = sensor_data.gyr.x * BMI270_GYR_FACTOR_SI;
            gyr_rads[1] = sensor_data.gyr.y * BMI270_GYR_FACTOR_SI;
            gyr_rads[2] = sensor_data.gyr.z * BMI270_GYR_FACTOR_SI;
        }
    }

    return rslt;
}


float roll = 0, pitch = 0, yaw = 0; 
// 欧拉角存储变量
static float Xk_[3] = {0};  
// 先验估计值
static float Xk[3] = {0};
// 后验估计值
static float Uk[3] = {0};
// 系统输入向量
static float Zk[3] = {0};
// 测量状态向量
static float Pk[3] = {1, 1, 1};
// 后验误差协方差矩阵
static float Pk_[3] = {0};
// 先验误差协方差矩阵
static float K[3] = {0};
// 卡尔曼增益矩阵
static float Q[3] = {1, 1, 1};
// 系统噪声协方差矩阵
static float R[3] = {1, 1, 1};
// 测量噪声协方差矩阵
static float T = 0.002f;
// 离散周期

// 基于卡尔曼滤波器的姿态解算函数
void kalman_filter_attitude_solution(float gx, float gy, float gz, float ax, float ay, float az)
{
    // Step 1：计算系统输入向量（欧拉角导数）
    Uk[0] = gx + sin(Xk[0]) * tan(Xk[1]) * gy + cos(Xk[0]) * tan(Xk[1]) * gz;
    Uk[1] = cos(Xk[0]) * gy - sin(Xk[0]) * gz;
    Uk[2] = sin(Xk[0]) * gy / cos(Xk[1]) + cos(Xk[0]) * gz / cos(Xk[1]);

    // Step 2：先验估计
    Xk_[0] = Xk[0] + T * Uk[0];
    Xk_[1] = Xk[1] + T * Uk[1];
    Xk_[2] = Xk[2] + T * Uk[2];

    // Step 3：先验误差协方差矩阵
    Pk_[0] = Pk[0] + Q[0];
    Pk_[1] = Pk[1] + Q[1];
    Pk_[2] = Pk[2] + Q[2];

    // Step 4：计算卡尔曼增益
    K[0] = Pk_[0] / (Pk_[0] + R[0]);
    K[1] = Pk_[1] / (Pk_[1] + R[1]);
    K[2] = 0;

    // Step 5：获取测量数据
    Zk[0] = atan(ay / az);
    Zk[1] = -atan(ax / (sqrt(ay * ay + az * az)));
    Zk[2] = 0;

    // Step 6：后验估计
    Xk[0] = (1 - K[0]) * Xk_[0] + K[0] * Zk[0];
    Xk[1] = (1 - K[1]) * Xk_[1] + K[1] * Zk[1];
    Xk[2] = Xk_[2];

    // Step 7：后验误差协方差矩阵
    Pk[0] = (1 - K[0]) * Pk_[0];
    Pk[1] = (1 - K[1]) * Pk_[1];
    Pk[2] = Pk_[2];

    // 转换为角度制
    roll = Xk[0] / 3.141f * 180.f;
    pitch = Xk[1] / 3.141f * 180.f;
    yaw = Xk[2] / 3.141f * 180.f;
}


uint8_t imu_update_flag = 0;  // IMU 数据更新标志位

/**
  * @brief  定时器更新中断回调函数 (每次计数溢出时调用)
  * @param  htim: 定时器句柄指针
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    /* 判断是否是 TIM1 触发的中断 */
    if (htim->Instance == TIM1) 
    {
        imu_update_flag = 1;   
    }
}
