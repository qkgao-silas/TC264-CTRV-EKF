
#ifndef _MAIN_CONTROL_H_
#define _MAIN_CONTROL_H_

#include "zf_common_headfile.h"
/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                 发车、切点                                   *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/
extern float departure_azimuth;
extern float departure_distance;
extern float departure_journey;
extern uint8 flag_gimbal_departure;

extern int point_need_adjust_order;
extern uint8 total_points_num;
extern uint8 preset_point_num;
extern uint8 temp_point_num;
extern uint8 next_point_order;

extern uint8 yaw_calibrated;
extern float distance;
extern float total_distance;
extern float azimuth;
extern float start_azimuth;

extern void car_departure(void);
extern void change_point(void);

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                   方向环                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

#define SERVO_MOTOR_PWM (ATOM1_CH1_P33_9)
#define SERVO_MOTOR_FREQ (100)

// #define STEER_MID_DUTY (1620) // 第一辆车
// #define STEER_RANGE (320)
// #define STEER_LEFT_DUTY (1940)
// #define STEER_RIGHT_DUTY (1300)

#define STEER_MID_DUTY (1450) // 第二辆车
#define STEER_RANGE (300)
#define STEER_LEFT_DUTY (1750)
#define STEER_RIGHT_DUTY (1150)

#define ZF_OSCILLOSCOPE 0 // 0： 关闭  1： 打开逐飞助手示波器
#define MT9V03X_MODE 2    // 1：搜线镜头环 2：X偏差镜头环
#define DEBUG_SPEED 0     // 0：关闭debug速度环 1：开启debug速度环
#define COURSE3_MODE 1    // 1：开启镜头循迹桥洞 2：imu闭环去程，gps返程 3 纯gps循迹科三

#define REMOTE_CONTROL 1 // 0：关闭遥控模式  1：打开遥控模式
#define STORAGE_MODE 2   // 1：乘100万除100万存点方法（采点）  2：地址位运算存点方法（采点）  3：地址位运算存点方法（预设点）
#define PRESET_OR_NOT 1  // 0 : 不使用预设路径  1： 使用预设路径
#define PRESET_COURSE 1  // 1 : 科一  2： 科二  3：科三

typedef struct pid_struct
{
    float kp;
    float ki;
    float kd;
} pid_struct;

extern uint32 steer_duty;
extern int flag_menu_enable;

extern float degree_error;
extern pid_struct azimuth_yaw_steer_pid;

extern float mt9v03x_error;
extern int8 image_mid;
extern int rows_error[MT9V03X_H];
extern pid_struct mt9v03x_steer_pid;
extern pid_struct pure_imu_steer_pid;

extern float constrain_float(float amt, float low, float high);
extern float positional_direction_pid(double dir_error, float middle, float range, pid_struct pid);

extern void azimuth_yaw_dir_loop(void);
extern void mt9v03x_dir_loop(void);
extern void imu_dir_loop(void);
/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                   速度环                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

#define DIR_CH1 (P02_4)
#define PWM_CH1 (ATOM0_CH5_P02_5)

#define DIR_CH2 (P02_6)
#define PWM_CH2 (ATOM0_CH7_P02_7)

#define ENCODER2_TIM (TIM5_ENCODER)
#define ENCODER2_PLUS (TIM5_ENCODER_CH1_P10_3)
#define ENCODER2_DIR (TIM5_ENCODER_CH2_P10_1)

#define ENCODER1_TIM (TIM2_ENCODER)            // 编码器定时器
#define ENCODER1_PLUS (TIM2_ENCODER_CH1_P33_7) // 编码器计数端口
#define ENCODER1_DIR (TIM2_ENCODER_CH2_P33_6)  // 编码器方向采值端口

extern int8 current_course;

extern int16 brake_satisfaction_count;
extern uint8 bridge_point_order;
extern uint8 bumpy_point_order;
extern uint8 lawn_point_order;
extern uint8 slope_point_order;
extern uint8 course3_first_turn_about_order;
extern uint8 course3_second_turn_about_order;

extern uint8 cone_number;
extern pid_struct speed_pid; // 增量式速度环pi
extern int16 target_speed;
extern int32 final_motor_duty;
extern uint16 flag_stall_protect;

extern uint8 flag_bridge_detcet;
extern float turn_about_distance;
extern float last_turn_about_distance;

extern int16 positional_speed_pid(int16 target_speed, int16 real_speed, int16 range, pid_struct pid);
extern int16 incremental_speed_pid(int16 target_speed, int16 real_speed, int16 range, pid_struct pid);

extern void debug_closed_speed_loop(void);
extern void debug_mt9v03x_speed(void);

extern void cl_course1_motor_control(void);
extern void cl_course2_motor_control(void);
extern void cl_course3_motor_control(void);

extern void stall_protection(void);
extern void all_course_speed_control(void);
/*
科一  far 26 veer 20   6.6m/s

*/
#endif
