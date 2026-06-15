
#ifndef _PERIPHERALS_H_
#define _PERIPHERALS_H_

#include "zf_common_headfile.h"

/****************************** 跑车参数 ******************************/
// 车模点位与目标点间距远时的目标速度
extern int16 course1_far_point_spacing_speed; // course1
extern int16 course2_far_point_spacing_speed; // course2
extern int16 course3_far_point_spacing_speed; // course3

extern int16 veer_speed; // 车模点位与目标点间距近时(即切换点位转弯时)的目标速度

extern int16 cone_speed;          // 绕锥桶的目标速度
extern int16 course2_start_speed; // 科二往第一个锥桶点出发的目标速度

extern int16 bridge_speed; // 桥洞循迹时的目标速度
extern int16 bumpy_speed;  // 路肩颠簸路段的目标速度
extern int16 slope_speed;  // 坡道的目标速度

extern int16 element_basic_speed; // 科三元素间行驶的基础速度

extern float change_point_distance;         // 掉头点的换点距离
extern float cone_change_point_distance;    // 绕锥桶的换点距离
extern float element_change_point_distance; // 科三不同点位的换点距离

// 比 换点距离 远的距离，表示进入下个目标点的范围内
extern float course1_point_range_distance;  // 科一 进入掉头点范围开始线性减速的距离
extern float course23_point_range_distance; // 科二,科三 进入掉头点范围开始线性减速的距离
extern float element_range_distance;        // 科三 进入元素范围开始线性减速的距离
/****************************** 电机 ******************************/
extern int16 encoder[2], last_encoder[2];
extern int16 real_speed;
extern float encoder_speed_mps;
extern float mt9v03x_journey;
extern float target_mt9v03x_journey;
extern uint8 start_search_line;
extern void motor_output(int32 result_duty);
extern void encoder_get_journey_speed(void);

/****************************** 镜头 ******************************/
#define WHITE 255
#define BLACK 0

extern uint8 camera_image[MT9V03X_H][MT9V03X_W];
extern int left_border[MT9V03X_H];
extern int right_border[MT9V03X_H];
extern int mid_line[MT9V03X_H];
extern int white_start_row;
extern int white_end_row;
extern uint8 fixed_threshold;
extern int32 total_error;
extern int32 total_white_pixel_count;

extern void image_process(void);
/****************************** flash ******************************/
#define POINTS_COORDINATE_PAGE_INDEX 3
#define FLAG_PAGE_INDEX 4
#define DIRECTION_PID_PAGE_INDEX 5
#define MOTOR_DUTY_PAGE_INDEX 6
#define DISTANCE_PAGE_INDEX 7
#define COURSE2_PAGE_INDEX 8
#define COURSE3_PAGE_INDEX 9

extern void read_flash_data(void);
extern void save_flash_data(void);
extern void clear_flash_data(void);
extern void check_flash_page_data_exist(void);
/****************************** 遥控 ******************************/
#define X6F_CH1 (P33_6) // 方向舵通道
#define X6F_CH2 (P33_7) // 油门通道
#define X6F_CH3 (P21_2) // 指示按钮通道
#define X6F_CH4 (P21_3) // 拨动挡位通道
#define X6F_CH5 (P02_4) // 旋钮通道1 P02_6
#define X6F_CH6 (P02_5) // 旋钮通道2 P02_7

extern gpio_pin_enum x6f_pin_map[6];
extern int16 x6f_count[6];
extern int16 x6f_out[6];

extern volatile int flag_car_stop;
extern volatile int flag_remote_control;
extern int servo_value, motor_value;

extern void x6f_scan(void);
extern void remote_control(void);
extern void debug_closed_speed_loop(void);
/****************************** imu ******************************/
#if 1
#define SAMPLE_RATE 200.0f           // 1kHz采样
#define BETA_DEF 0.3f                 // 加速计融合系数
#define ZETA_DEF 0.003f               // 漂移补偿系数
#define DEG_TO_RAD 0.017453292519943f // pai / 180
#define RAD_PER_DEG (PI / 180.0f)

typedef struct
{
    float q0;
    float q1;
    float q2;
    float q3;
    float roll;
    float pitch;
    float yaw;
    float beta; // 融合系数
    float zeta; // 积分漂移补偿系数
    float dt;   // 采样周期
} quaternion;

extern quaternion quat;
extern float quaternion_yaw_rate_rad_s;
extern void quaternion_init(void);
extern void quaternion_update(void);
extern quaternion *get_euler_angles(void);
extern float inv_sqrt(float x);
extern void euler_to_quaternion(float roll_deg, float pitch_deg, float yaw_deg);
#endif

/****************************** 初始化 ******************************/
#define IPS200_TYPE (IPS200_TYPE_SPI) // IPS200_TYPE_PARALLEL8  IPS200_TYPE_SPI

extern seekfree_assistant_oscilloscope_struct oscilloscope_data;
extern uint8 flag_buzzer_ring;
extern uint8 buzzer_count;

extern void main_control_variables_init(void);
extern void buzzer_check(void);
extern void servo_init(void);
extern void bldc_init(void);
extern void encoder_init(void);

extern void remote_init(void);
extern void key_led_init(void);

extern void car_init(void);

#endif
