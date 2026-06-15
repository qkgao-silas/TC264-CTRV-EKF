
#include "zf_common_headfile.h"
#include "ctrv_ekf.h"

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                   速度环                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/
/* 细腻控制在越野上的体现是：根据点位距离线性设置电机pwm+准备通过下一点时，根据不同点位应用不同的速度控制*/
/* 参数就三个，点位数量，距离，速度。三个参数根据彼此的特性组合起来成为速度控制逻辑*/

// 所有有关点数的变量，都写在此处，方便查阅
int point_need_adjust_order = 0;
uint8 total_points_num = 0;
uint8 preset_point_num = 0;
uint8 temp_point_num = 0;
uint8 next_point_order = 1;            // 目标点位序号,因为有固定发车点位,所以初始的点位数组的目标点位的下标为1
gps_point points_order[30] = {{0, 0}}; // 采点 存储点位的经纬度数据
gps_point temp_points[30] = {{0, 0}};  //  临时存储点位的经纬度数据的数组

uint8 yaw_calibrated = 0; // 万向发车矫正完成标志位
float distance = 0;       // 点位之间的距离
float total_distance = 0; // 目标点的上一点与目标点的距离
float azimuth = 0;
float start_azimuth = 0; // 固定发车点到第一个点的角度,用于判断gps飘的程度

pid_struct speed_pid;
int16 target_speed = 0;
int32 final_motor_duty = 0;

int16 positional_speed_pid(int16 target_speed, int16 real_speed, int16 range, pid_struct pid)
{
    int16 error;
    float p_out, i_out, d_out;
    static float error_sum, error_last, positional_pid_output;

    error = target_speed - real_speed;
    error_sum += error;
    error_sum = constrain_float(error_sum, -range, range); // 限幅

    if (target_speed == 0)
        error_sum = 0;

    p_out = pid.kp * error;
    i_out = pid.ki * error_sum;
    d_out = pid.kd * (error - error_last);

    positional_pid_output = p_out + i_out + d_out;
    positional_pid_output = constrain_float(positional_pid_output, -range, range); // 限幅

    error_last = error;

    return positional_pid_output;
}

// 未使用
int16 incremental_speed_pid(int16 target_speed, int16 real_speed, int16 range, pid_struct pid)
{
    float error, p_out, i_out, d_out;
    static float error_last, error_previous, incremental_pid_output;

    error = target_speed - real_speed;

    p_out = pid.kp * (error - error_last);
    i_out = pid.ki * error;
    d_out = pid.kd * (error - 2 * error_last + error_previous);

    incremental_pid_output += p_out + i_out + d_out;
    incremental_pid_output = constrain_float(incremental_pid_output, -range, range); // 限幅

    error_previous = error_last;
    error_last = error;

    return incremental_pid_output;
}

void debug_closed_speed_loop(void) // 调试速度环
{
    if (flag_car_stop == 1)
    {
        target_speed = 0;
    }
    else if (x6f_out[3] > 100 && x6f_out[3] <= 135)
    {
        target_speed = 100;
    }
    else if (x6f_out[3] > 135 && x6f_out[3] <= 155)
    {
        target_speed = 130;
    }
    else if (x6f_out[3] > 155 && x6f_out[3] <= 200)
    {
        target_speed = 160;
    }
    else
    {
        target_speed = 0;
    }
    final_motor_duty = positional_speed_pid(target_speed, real_speed, 6000, speed_pid);
    motor_output(final_motor_duty);
}

void debug_mt9v03x_speed(void) // 调桥洞速度
{
    if (total_white_pixel_count > 30)
    {
        target_speed = bridge_speed;
        final_motor_duty = positional_speed_pid(target_speed, real_speed, 4200, speed_pid);
        motor_output(final_motor_duty);
    }
    else
    {
        target_speed = 0;
        final_motor_duty = positional_speed_pid(target_speed, real_speed, 4200, speed_pid);
        motor_output(final_motor_duty);
    }
}

uint16 flag_stall_protect = 0;
// 急刹车也会触发，没办法保护的同时不误触发
void stall_protection(void) // 堵转保护
{
    static uint8 stall_protect_count;
    if (fabs(real_speed) < 30 && (fabs(final_motor_duty) > 2000))
        stall_protect_count++;
    else
        stall_protect_count = 0;
    if (stall_protect_count > 149) // 20 * 150 = 3s
        flag_stall_protect = 1;
}

int8 current_course;
uint8 cone_number;

uint8 slope_point_order = 0;
uint8 bridge_point_order = 0;
uint8 bumpy_point_order = 0;
uint8 lawn_point_order = 0;
uint8 course3_first_turn_about_order = 0;
uint8 course3_second_turn_about_order = 0;
/********************************************** **********************************************/
/******************************   电机 闭环（close loop --> cl）  ******************************/
/********************************************** **********************************************/
void cl_course1_motor_control(void)
{                     // 闭环采3个点
    int16 temp_speed; // 线性减速会有速度过小停车的现象，故引入此变量
    static int16 destination_range;
    destination_range = get_two_points_distance(ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude(), temp_points[total_points_num - 1].lat, temp_points[total_points_num - 1].lon); // 终点

    if (next_point_order < temp_point_num)
    {
        if (steer_duty == STEER_LEFT_DUTY || steer_duty == STEER_RIGHT_DUTY || destination_range < 3) // || turn_about_range < 1.5
        {
            target_speed = veer_speed;
        }
        else if ((next_point_order == 1 || next_point_order == 2) && distance > change_point_distance && distance < course1_point_range_distance)
        { // 接近掉头点 或 接近终点   线性减速
            temp_speed = (uint16)(course1_far_point_spacing_speed * (distance / total_distance));
            target_speed = temp_speed > (veer_speed) ? temp_speed : (veer_speed);
        }
        else
        {
            target_speed = course1_far_point_spacing_speed;
        }
    }
    else if (next_point_order >= temp_point_num)
    {
        target_speed = 0;
    }
    final_motor_duty = positional_speed_pid(target_speed, real_speed, 8000, speed_pid);
    motor_output(final_motor_duty);
}

void cl_course2_motor_control(void)
{
    int16 temp_speed; // 线性减速会有速度过小停车的现象，故引入此变量
    static int16 destination_range;
    destination_range = get_two_points_distance(ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude(), temp_points[total_points_num - 1].lat, temp_points[total_points_num - 1].lon); // 终点

    if (next_point_order < temp_point_num)
    {
        if (steer_duty == STEER_LEFT_DUTY || steer_duty == STEER_RIGHT_DUTY || destination_range < 3) //  || distance < cone_change_point_distance || turn_about_range < 1.5
        {                                                                                             // 舵机角度最大值 或 切点 或 在掉头点n米范围内（防止没有掉过头就直接猛加速，冲歪）
            target_speed = veer_speed;
        }
        else if (next_point_order == 1 || next_point_order == cone_number + 2)
        { // 正向 或 反向 往第一个锥桶点前进的速度
            temp_speed = (uint16)(course2_start_speed * (distance / total_distance));
            target_speed = temp_speed > (veer_speed + 40) ? temp_speed : (veer_speed + 40);
        }
        else if ((next_point_order == cone_number + 1 || next_point_order == total_points_num - 1) && distance > change_point_distance && distance < course23_point_range_distance)
        { // 正向往掉头点前进 或 接近终点  接近这些点时线性减速
            temp_speed = (uint16)(course2_far_point_spacing_speed * (distance / total_distance));
            target_speed = temp_speed > (veer_speed) ? temp_speed : (veer_speed);
        }
        else if (next_point_order == cone_number + 1 || next_point_order == total_points_num - 1)
        { // 以上俩个特殊点  全速前进
            target_speed = course2_far_point_spacing_speed;
        }
        else // 绕锥桶的速度
        {
            // target_speed = (uint16)(cone_speed * (distance / total_distance));    // 锥桶间距短，单这一句即可
            temp_speed = (uint16)(cone_speed * (distance / total_distance)); // 锥桶间距长使用以下两句
            target_speed = temp_speed > (veer_speed) ? temp_speed : (veer_speed);
        }
    }
    else if (next_point_order >= temp_point_num)
    {
        target_speed = 0;
    }
    final_motor_duty = positional_speed_pid(target_speed, real_speed, 6000, speed_pid);
    motor_output(final_motor_duty);
}

uint8 flag_bridge_detcet = 0;
float turn_about_distance = 0;
float last_turn_about_distance = 0;
float lawn_distance = 0;
#if COURSE3_MODE == 1 || COURSE3_MODE == 3
void cl_course3_motor_control(void)
{                     // 掉头点采一个
    int16 temp_speed; // 线性减速会有速度过小停车的现象，故引入此变量
    static int16 destination_range;
    destination_range = get_two_points_distance(ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude(), temp_points[total_points_num - 1].lat, temp_points[total_points_num - 1].lon); // 终点

    if (next_point_order < temp_point_num)
    {
        if (steer_duty == STEER_LEFT_DUTY || steer_duty == STEER_RIGHT_DUTY || destination_range < 3) // || distance < element_change_point_distance || first_turn_about_range < 1.5 || second_turn_about_range < 1.5
        {
            target_speed = veer_speed;
        }
        else if ((next_point_order == bumpy_point_order || next_point_order == course3_first_turn_about_order) && distance > change_point_distance && distance < course23_point_range_distance)
        { // 冲刺接近桥洞 + 第一个掉头点 + 终点   && next_point_order == total_points_num - 1
            temp_speed = (uint16)(course3_far_point_spacing_speed * (distance / total_distance));
            target_speed = temp_speed > (veer_speed) ? temp_speed : (veer_speed);
        }
        else if (next_point_order == total_points_num - 1)
        { // 终点
            // target_speed = bumpy_speed + 20;
            target_speed = course3_far_point_spacing_speed;
        }
        else if ((next_point_order == bridge_point_order || next_point_order == slope_point_order) && distance > element_change_point_distance && distance < element_range_distance)
        {
            temp_speed = (uint16)(element_basic_speed * (distance / total_distance));
            target_speed = temp_speed > (veer_speed + 20) ? temp_speed : (veer_speed + 20); // 三个科目veer_speed都设为60
        }
        else if (next_point_order == bridge_point_order || next_point_order == slope_point_order)
        {
            target_speed = element_basic_speed;
        }
#if COURSE3_MODE == 1
        else if (next_point_order == bridge_point_order + 1 || flag_bridge_detcet) // 桥洞点位不准确，用标志位控制速度
        {
            target_speed = bridge_speed;
        }
#endif
        else if (next_point_order == bridge_point_order + 1) // 桥洞点位不准确，用标志位控制速度
        {
            target_speed = element_basic_speed;
        }
        else if (next_point_order == bumpy_point_order + 1)
        {
            target_speed = bumpy_speed;
        }
        else if (next_point_order == slope_point_order + 1)
        {
            target_speed = slope_speed;
        }
        else
        {
            target_speed = course3_far_point_spacing_speed;
        }
    }
    else if (next_point_order >= temp_point_num)
    {
        target_speed = 0;
    }
    final_motor_duty = positional_speed_pid(target_speed, real_speed, 6000, speed_pid);
    motor_output(final_motor_duty);
}
#elif COURSE3_MODE == 2
void cl_course3_motor_control(void)
{                     // 掉头点采一个
    int16 temp_speed; // 线性减速会有速度过小停车的现象，故引入此变量
    static int16 destination_range;
    destination_range = get_two_points_distance(ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude(), temp_points[total_points_num - 1].lat, temp_points[total_points_num - 1].lon); // 终点

    if (next_point_order < temp_point_num)
    {
        if (steer_duty == STEER_LEFT_DUTY || steer_duty == STEER_RIGHT_DUTY || destination_range < 3) // || distance < element_change_point_distance || first_turn_about_range < 1.5 || second_turn_about_range < 1.5
        {
            target_speed = veer_speed;
        }
        else if (next_point_order == course3_first_turn_about_order)
        { // 第一个掉头点
            temp_speed = (uint16)(course3_far_point_spacing_speed * (distance / total_distance));
            target_speed = temp_speed > (veer_speed) ? temp_speed : (veer_speed);
        }
        else if (next_point_order < bridge_point_order + 2)
        { // 桥洞任务完成之前
            target_speed = bridge_speed + 30;
        }
        else if (next_point_order < course3_first_turn_about_order + 1)
        { // 调头之前
            target_speed = course3_far_point_spacing_speed;
        }
        else if (next_point_order == total_points_num - 1)
        { // 终点
            target_speed = slope_speed + 20;
        }
        else if ((next_point_order == slope_point_order || next_point_order == bumpy_point_order) && distance > element_change_point_distance && distance < element_range_distance)
        {
            temp_speed = (uint16)(element_basic_speed * (distance / total_distance));
            target_speed = temp_speed > (veer_speed + 20) ? temp_speed : (veer_speed + 20); // 三个科目veer_speed都设为60
        }
        else if (next_point_order == slope_point_order || next_point_order == bumpy_point_order)
        {
            target_speed = element_basic_speed;
        }
        else if (next_point_order == bumpy_point_order + 1)
        {
            target_speed = bumpy_speed;
        }
        else if (next_point_order == slope_point_order + 1)
        {
            target_speed = slope_speed;
        }
        else
        {
            target_speed = course3_far_point_spacing_speed;
        }
    }
    else if (next_point_order >= temp_point_num)
    {
        target_speed = 0;
    }
    final_motor_duty = positional_speed_pid(target_speed, real_speed, 6000, speed_pid);
    motor_output(final_motor_duty);
}
#endif

/********************************************** **********************************************/
/******************************            速度环主控           ******************************/
/********************************************** **********************************************/
void all_course_speed_control(void)
{
    // 整体的流程是：gps采点→按键应用点位偏差矫正+矫正路径点坐标→点位存 入flash→发车
    // 发车的逻辑是 先选科目，再调标志位，最后发车
    if (!flag_remote_control && !flag_car_stop && !flag_stall_protect)
    { // 不遥控 没停车 没堵转保护
#if DEBUG_SPEED == 1
        debug_closed_speed_loop();
        debug_mt9v03x_speed();
#elif DEBUG_SPEED == 0
        if (!gnss.state || fabs(quat.roll) > 40 || fabs(quat.pitch) > 40 || (current_course == 1 && distance > 150) || (current_course == 3 && distance > 20) || flag_stall_protect == 1)
        { // 无gps信号 或 翻车 或 失控跑老远 或 堵转
            target_speed = 0;
            final_motor_duty = positional_speed_pid(target_speed, real_speed, 4200, speed_pid);
            motor_output(final_motor_duty);
#if REMOTE_CONTROL == 0
            flag_car_stop = 1; // 不使用遥控器的时候打开
#endif
        }
        else if (current_course == 1)
        {
            cl_course1_motor_control();
        }
        else if (current_course == 2)
        {
            cl_course2_motor_control();
        }
        else if (current_course == 3)
        {
            cl_course3_motor_control();
        }
#endif
    }
    else if (flag_car_stop)
    {
        target_speed = 0;
        final_motor_duty = positional_speed_pid(target_speed, real_speed, 4200, speed_pid);
        motor_output(final_motor_duty);

        pwm_set_duty(SERVO_MOTOR_PWM, STEER_MID_DUTY);
    }
}

uint32 steer_duty = STEER_MID_DUTY;
/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                   方向环                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

float constrain_float(float amt, float low, float high)
{ // float类型
    return ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)));
}

float positional_direction_pid(double dir_error, float middle, float range, pid_struct pid)
{
    double error;
    float p_out, i_out, d_out;
    static float error_sum, error_last, direction_pid_output;

    error = dir_error;
    error_sum += error;
    error_sum = constrain_float(error_sum, middle - range, middle + range); // 限幅

    p_out = pid.kp * error;
    i_out = pid.ki * error_sum;
    d_out = pid.kd * (error - error_last);

    direction_pid_output = middle - (p_out + i_out + d_out);                                      // 这里可能为+也可能为-，自行根据跑车情况更改
    direction_pid_output = constrain_float(direction_pid_output, middle - range, middle + range); // 限幅

    error_last = error;

    return direction_pid_output;
}

/********************************************** **********************************************/
/****************************** imu + gps配合导航 角度差方向环pd ******************************/
/********************************************** **********************************************/
float degree_error = 0;
pid_struct azimuth_yaw_steer_pid; // imu+gps配合导航角度差方向环pd
void azimuth_yaw_dir_loop(void)   // imu + gps角度差方向环
{                                 // 四元数算出的yaw是-180~180，所以不用再规划，直接用
    degree_error = azimuth - quat.yaw;

    if (degree_error > 180)
        degree_error -= 360;
    else if (degree_error < -180)
        degree_error += 360;
    else
        degree_error = +degree_error;

    steer_duty = (uint32)positional_direction_pid(degree_error, STEER_MID_DUTY, STEER_RANGE, azimuth_yaw_steer_pid);
    if (flag_remote_control == 0 && flag_car_stop == 0)
        pwm_set_duty(SERVO_MOTOR_PWM, steer_duty);
}

/********************************************** **********************************************/
/***************************************** 镜头方向环 *****************************************/
/********************************************** **********************************************/
int8 image_mid = MT9V03X_W / 2; // 图像中线
int rows_error[MT9V03X_H];      // 每行的error值
float mt9v03x_error = 0;
pid_struct mt9v03x_steer_pid; // 镜头方向环pd
void mt9v03x_dir_loop(void)
{
#if MT9V03X_MODE == 1
    int valid_rows = 0;
    // 检查是否有白色像素点
    if (white_start_row != -1 && white_end_row != -1)
    {
        // 在白色像素点的起始行和结束行范围内计算误差并累加
        for (int i = white_start_row; i <= white_end_row; i++)
        {
            rows_error[i] = mid_line[i] - image_mid; // 左右边界中值 - 图片中值 = error
            total_error += rows_error[i];
            valid_rows++;
        }
    }
    if (valid_rows > 0)
        mt9v03x_error = (float)(total_error / valid_rows);
    else
        mt9v03x_error = 0;
#elif MT9V03X_MODE == 2
    if (total_white_pixel_count > 30)
        mt9v03x_error = (float)(total_error / total_white_pixel_count);
    else
        mt9v03x_error = 0;
#endif

    steer_duty = (uint32)positional_direction_pid(mt9v03x_error, STEER_MID_DUTY, STEER_RANGE, mt9v03x_steer_pid);
    if (flag_remote_control == 0 && flag_car_stop == 0)
        pwm_set_duty(SERVO_MOTOR_PWM, steer_duty);
}
/********************************************** **********************************************/
/******************************         imu 角度差方向环pd          ******************************/
/********************************************** **********************************************/
pid_struct pure_imu_steer_pid;
void imu_dir_loop(void)
{ // 四元数算出的yaw是-180~180，所以不用再规划，直接用
    degree_error = 180 - quat.yaw;

    if (degree_error > 180)
        degree_error -= 360;
    else if (degree_error < -180)
        degree_error += 360;
    else
        degree_error = +degree_error;

    steer_duty = (uint32)positional_direction_pid(degree_error, STEER_MID_DUTY, STEER_RANGE, azimuth_yaw_steer_pid);
    if (flag_remote_control == 0 && flag_car_stop == 0)
        pwm_set_duty(SERVO_MOTOR_PWM, steer_duty);
}

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                 发车、切点                                   *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

float departure_azimuth = 0;
float departure_distance = 0;
float departure_journey = 0;     // 路程积分距离
uint8 flag_gimbal_departure = 0; // 1 表示使用万向发车逻辑   0 表示使用传统冲北初始化imu,再发车逻辑

void car_departure(void)
{
    if (flag_gimbal_departure == 1)
    {
        if (yaw_calibrated == 0)
        {
            departure_azimuth = get_two_points_azimuth(points_order[0].lat, points_order[0].lon, ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude());
            departure_distance = get_two_points_distance(points_order[0].lat, points_order[0].lon, ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude());
            if (departure_azimuth > 180)
            {
                departure_azimuth -= 360;
            }

            if (departure_distance > 3)
            { // 四元数被初始化为绕 Z 轴旋转 departure_ 度的姿态
                euler_to_quaternion(0.0f, 0.0f, departure_azimuth);
                yaw_calibrated = 1;
            }
        }
    }
    else
    {
        yaw_calibrated = 1;
    }
}

void change_point(void)
{
    distance = get_two_points_distance(ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude(), temp_points[next_point_order].lat, temp_points[next_point_order].lon);
    total_distance = get_two_points_distance(temp_points[next_point_order - 1].lat, temp_points[next_point_order - 1].lon, temp_points[next_point_order].lat, temp_points[next_point_order].lon);
    azimuth = get_two_points_azimuth(ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude(), temp_points[next_point_order].lat, temp_points[next_point_order].lon);

    if (azimuth > 180)
    {
        azimuth -= 360;
    }

    if (current_course == 1 && flag_car_stop == 0)
    {
        if (distance < change_point_distance)
        {
            next_point_order++;
            flag_buzzer_ring = 2;
        }
    }
    else if (current_course == 2 && flag_car_stop == 0)
    {
        if ((next_point_order == cone_number + 1 || next_point_order == total_points_num - 1) && distance < change_point_distance)
        { // 掉头点 和 终点 切点距离 要比 锥桶切点距离 大一点
            next_point_order++;
            flag_buzzer_ring = 2;
        }
        else if (distance < cone_change_point_distance)
        {
            next_point_order++;
            flag_buzzer_ring = 2;
        }
    }
    else if (current_course == 3 && flag_car_stop == 0)
    {
#if COURSE3_MODE == 1 || COURSE3_MODE == 3
        if (next_point_order == course3_first_turn_about_order && distance < change_point_distance + 1)
        { // 掉头点 切点距离 要比 元素切点距离 大一点
            next_point_order++;
            flag_buzzer_ring = 2;
        }
#elif COURSE3_MODE == 2
        last_turn_about_distance = turn_about_distance;
        turn_about_distance = get_two_points_distance(ctrv_ekf_get_latitude(), ctrv_ekf_get_longitude(), temp_points[0].lat, temp_points[0].lon);
        if (next_point_order < course3_first_turn_about_order + 1 && turn_about_distance > 40)
        {
            next_point_order = course3_first_turn_about_order + 1;
            flag_buzzer_ring = 2;
        }
#endif
        else if ((next_point_order == bridge_point_order || next_point_order == bridge_point_order + 1 || next_point_order == lawn_point_order || next_point_order == total_points_num - 1) && distance < change_point_distance)
        { // 桥洞 和 终点 切点距离 要比 元素切点距离 大一点
            next_point_order++;
            flag_buzzer_ring = 2;
        }
        else if (distance < element_change_point_distance)
        {
            next_point_order++;
            flag_buzzer_ring = 2;
        }
    }
}
/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****               科目四（需要创建新文件来写代码，因为代码量不少）                 *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

/* 我感觉 蛇形前进和后退的舵机采用例程加减舵机的模式来控制舵机（或直接给值）；前进或者后退10m的效果用编码器积分，
需要实际测试积分量；顺时针逆时针转圈用yaw闭环，舵机固定打角即可实现；停进停车区就需要在三个停车区分别采点，
根据采点的序号来区分停车区序号，然后用gps循迹即可到达停车区并停车；剩下的任务就是灯光任务了，根据灯光例程
里面显示不同字母数字的方法，即可把灯光的图案显示在灯板上。 */
