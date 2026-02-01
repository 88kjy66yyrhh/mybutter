#ifndef _BMI_USER_H
#define _BMI_USER_H

    extern uint8_t imu_update_flag;  // IMU 数据更新标志位
    extern float roll, pitch, yaw; // 来自 bmi_user.c 的全局变量

int8_t BMI270_Get_SI_Data(float acc_mps2[3], float gyr_rads[3]);
void kalman_filter_attitude_solution(float gx, float gy, float gz, float ax, float ay, float az);

#endif