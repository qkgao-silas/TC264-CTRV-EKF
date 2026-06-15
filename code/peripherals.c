
#include "zf_common_headfile.h"
#include "ctrv_ekf.h"

/***************************************************************************************
****************************************************************************************
*****                                                                               *****
*****                                     电机                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/
void motor_output(int32 result_duty)
{
    if (result_duty >= 0) // 正转
    {
        gpio_set_level(DIR_CH2, 1);
        pwm_set_duty(PWM_CH2, result_duty); // 计算占空比
    }
    else // 反转
    {
        gpio_set_level(DIR_CH2, 0);
        pwm_set_duty(PWM_CH2, -result_duty); // 计算占空比
    }
}

int16 encoder[2] = {0}, last_encoder[2] = {0};
int16 real_speed = 0;
float encoder_speed_mps = 0.0f;
float mt9v03x_journey = 0;
float target_mt9v03x_journey = 2800;
bool one_time = true;
void encoder_get_journey_speed(void)
{
    // encoder[0] = encoder_get_count(ENCODER1_TIM); // 采集对应编码器数据
    encoder[1] = encoder_get_count(ENCODER2_TIM); // 采集对应编码器数据

    // if (yaw_calibrated == 0)
    // {
    //     departure_journey += encoder[1];
    // }
    // else if (yaw_calibrated == 1)
    // {
    //     departure_journey = 0;
    // }

    real_speed = 0.7 * last_encoder[1] + 0.3 * encoder[1];
    encoder_speed_mps = (float)real_speed * CTRV_ENCODER_MPS_PER_COUNT;
    last_encoder[1] = encoder[1];

    // encoder_clear_count(ENCODER1_TIM); // 清除对应计数
    encoder_clear_count(ENCODER2_TIM); // 清除对应计数
}

/***************************************************************************************
****************************************************************************************
*****                                                                               *****
*****                                     镜头                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

uint8 camera_image[MT9V03X_H][MT9V03X_W];
int left_border[MT9V03X_H];
int right_border[MT9V03X_H];
int mid_line[MT9V03X_H];
int white_start_row = -1; // 图像白色像素点的起始行和结束行
int white_end_row = -1;
uint8 fixed_threshold = 0;
uint8 start_search_line = 1; // 搜线起始行
#if MT9V03X_MODE == 1        // 此为我修改的boat的镜头代码bug后可以使用的代码

void image_process(void)
{
    // 复制原始图像到处理图像
    for (int i = 0; i < MT9V03X_H; i++)
    {
        for (int j = 0; j < MT9V03X_W; j++)
        {
            camera_image[i][j] = mt9v03x_image[i][j];
        }
    }
    // 二值化处理
    for (int i = 0; i < MT9V03X_H; i++)
    {
        for (int j = 0; j < MT9V03X_W; j++)
        {
            if (camera_image[i][j] >= fixed_threshold)
            {
                camera_image[i][j] = WHITE;
            }
            else
            {
                camera_image[i][j] = BLACK;
            }
        }
    }

    // 临时变量用于记录当前帧的结果
    int current_start = -1;
    int current_end = -1;
    int32 temp_count = 0;
    // 遍历图像（排除边界）
    for (int i = start_search_line; i < MT9V03X_H - 1; i++) // 颠簸的车+镜头的抖动 有时候会看到天空，所以选择放弃前30行
    {
        for (int j = 1; j < MT9V03X_W - 1; j++)
        {
            if (camera_image[i][j] == WHITE)
            {
                // 如果是本帧第一次遇到白色像素
                if (current_start == -1)
                {
                    current_start = i;
                }
                current_end = i; // 更新结束行
                temp_count++;
            }
        }
    }
    // 更新全局变量
    white_start_row = current_start;
    white_end_row = current_end;
    total_white_pixel_count = temp_count;

    if (total_white_pixel_count > 30)
    {
        // 边界处理（修改为全行扫描，不依赖中线起始点）
        for (int i = 0; i < MT9V03X_H; i++)
        {
            left_border[i] = -1; // 初始化边界为无效值
            right_border[i] = -1;

            // 全行扫描左边界（从左到右找第一个 黑->白 跳变，单像素跳变）
            for (int j = 1; j < MT9V03X_W; j++)
            {
                if (camera_image[i][j - 1] == 0 && camera_image[i][j] == WHITE)
                {
                    left_border[i] = j; // 左边界为第一个白色像素的位置
                    break;
                }
            }
            if (left_border[i] == -1)
                left_border[i] = 0; // 未找到则设为最左边界

            // 全行扫描右边界（从右到左找第一个 白->黑 跳变，单像素跳变）
            for (int j = MT9V03X_W - 2; j >= 0; j--)
            {
                if (camera_image[i][j] == WHITE && camera_image[i][j + 1] == 0)
                {
                    right_border[i] = j; // 右边界为最后一个白色像素的位置
                    break;
                }
            }
            if (right_border[i] == -1)
                right_border[i] = MT9V03X_W - 1; // 未找到则设为最右边界

            mid_line[i] = (left_border[i] + right_border[i]) / 2; // 计算实际白色区域的中线

            // 恢复中线涂黑逻辑
            camera_image[i][mid_line[i]] = BLACK; // 将中线位置设为黑色
        }
    }
}
#elif MT9V03X_MODE == 2

int32 total_error = 0;
int32 total_white_pixel_count = 0;
void image_process(void)
{
    for (int i = 0; i < MT9V03X_H; i++)
    {
        for (int j = 0; j < MT9V03X_W; j++)
        {
            camera_image[i][j] = mt9v03x_image[i][j];
        }
    }

    for (int i = 0; i < MT9V03X_H; i++)
    {
        for (int j = 0; j < MT9V03X_W; j++)
        {
            if (camera_image[i][j] >= fixed_threshold)
            {
                camera_image[i][j] = WHITE;
            }
            else
            {
                camera_image[i][j] = BLACK;
            }
        }
    }

    int32 temp_count = 0;
    int32 temp_error = 0;
    for (int i = start_search_line; i < MT9V03X_H - 1; i++) // 颠簸的车+镜头的抖动 有时候会看到天空，所以选择放弃前30行
    {
        for (int j = 1; j < MT9V03X_W - 1; j++)
        {
            if (camera_image[i][j] == WHITE)
            {
                temp_error += j - image_mid;
                temp_count++;
            }
        }
    }
    total_error = temp_error;
    total_white_pixel_count = temp_count;
}
#endif

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                    flash                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/
// 存入 读取 清除扇页 检查扇页是否有内容

double flash_read_data1 = 0;
uint32 *save_pointer1;
double flash_read_data2 = 0;
uint32 *save_pointer2;
void save_flash_data(void)
{
    {
        flash_buffer_clear();
        if (flash_check(0, POINTS_COORDINATE_PAGE_INDEX))
        {
            flash_erase_page(0, POINTS_COORDINATE_PAGE_INDEX);
        }

#if STORAGE_MODE == 1
        for (uint8 i = 0; i < total_points_num; i++)
        {
            flash_union_buffer[i * 2].uint32_type = (int)(points_order[i].lat * 1000000);
            flash_union_buffer[i * 2 + 1].uint32_type = (int)(points_order[i].lon * 1000000);
            printf("%.6f\t", flash_union_buffer[i * 2].uint32_type);
            printf("%.6f\n", flash_union_buffer[i * 2 + 1].uint32_type);
        }

#elif STORAGE_MODE == 2
        for (uint8 i = 0; i < total_points_num; i++)
        {
            save_pointer1 = NULL;
            save_pointer2 = NULL; // 调用之前先清空指针

            save_pointer1 = (uint32 *)&points_order[i].lat;                 // double 8个字节  uint32 4个字节 显式
            flash_union_buffer[i * 4 + 0].uint32_type = *save_pointer1;     // 低4位
            flash_union_buffer[i * 4 + 1].uint32_type = *(++save_pointer1); // 高4位

            // ①获取 点位坐标数组所有点位信息 的内存地址。②将这个地址转换为 uint32 类型的指针。
            // ③将转换后的指针赋值给 save_pointer2变量
            save_pointer2 = (uint32 *)&points_order[i].lon;
            flash_union_buffer[i * 4 + 2].uint32_type = *save_pointer2;
            flash_union_buffer[i * 4 + 3].uint32_type = *(++save_pointer2);

            printf("\r\n存入的数据(第%d次):%.20f,%.20f\r\n", (i + 1), points_order[i].lat, points_order[i].lon);
        }
#elif STORAGE_MODE == 3
        for (uint8 i = 0; i < preset_point_num; i++)
        {
            save_pointer1 = NULL;
            save_pointer2 = NULL; // 调用之前先清空指针

            save_pointer1 = (uint32 *)&preset_path[i].lat;
            flash_union_buffer[i * 4 + 0].uint32_type = *save_pointer1;
            flash_union_buffer[i * 4 + 1].uint32_type = *(++save_pointer1);

            // ①获取 点位坐标数组所有点位信息 的内存地址。②将这个地址转换为 uint32 类型的指针。
            // ③将转换后的指针赋值给 save_pointer2变量
            save_pointer2 = (uint32 *)&preset_path[i].lon;
            flash_union_buffer[i * 4 + 2].uint32_type = *save_pointer2;
            flash_union_buffer[i * 4 + 3].uint32_type = *(++save_pointer2);

            printf("\r\n存入的数据(第%d次):%.20f,%.20f\r\n", (i + 1), preset_path[i].lat, preset_path[i].lon);
        }
#endif
        flash_write_page_from_buffer(0, POINTS_COORDINATE_PAGE_INDEX);
    }
    // flash buffer variable
    {
        flash_buffer_clear();
        if (flash_check(0, FLAG_PAGE_INDEX))
        {
            flash_erase_page(0, FLAG_PAGE_INDEX);
        }
        flash_union_buffer[0].uint8_type = total_points_num;
        flash_union_buffer[1].int8_type = current_course;

        flash_write_page_from_buffer(0, FLAG_PAGE_INDEX);
    }

    {
        flash_buffer_clear();
        if (flash_check(0, DIRECTION_PID_PAGE_INDEX))
        {
            flash_erase_page(0, DIRECTION_PID_PAGE_INDEX);
        }
        flash_union_buffer[0].float_type = speed_pid.kp;
        flash_union_buffer[1].float_type = speed_pid.ki;
        flash_union_buffer[2].float_type = speed_pid.kd;

        flash_union_buffer[3].float_type = mt9v03x_steer_pid.kp;
        flash_union_buffer[4].float_type = mt9v03x_steer_pid.kd;

        flash_union_buffer[5].float_type = azimuth_yaw_steer_pid.kp;
        flash_union_buffer[6].float_type = azimuth_yaw_steer_pid.kd;

        flash_union_buffer[7].float_type = pure_imu_steer_pid.kp;
        flash_union_buffer[8].float_type = pure_imu_steer_pid.kd;

        flash_write_page_from_buffer(0, DIRECTION_PID_PAGE_INDEX);
    }

    {
        flash_buffer_clear();
        if (flash_check(0, MOTOR_DUTY_PAGE_INDEX))
        {
            flash_erase_page(0, MOTOR_DUTY_PAGE_INDEX);
        }
        flash_union_buffer[0].int16_type = course1_far_point_spacing_speed;
        flash_union_buffer[1].int16_type = course2_far_point_spacing_speed;
        flash_union_buffer[2].int16_type = course3_far_point_spacing_speed;
        flash_union_buffer[3].int16_type = veer_speed;
        flash_union_buffer[4].int16_type = cone_speed;
        flash_union_buffer[5].int16_type = course2_start_speed;
        flash_union_buffer[6].int16_type = bridge_speed;
        flash_union_buffer[7].int16_type = bumpy_speed;
        flash_union_buffer[8].int16_type = slope_speed;
        flash_union_buffer[9].int16_type = element_basic_speed;
        flash_union_buffer[10].int16_type = far_speed_stride;
        flash_write_page_from_buffer(0, MOTOR_DUTY_PAGE_INDEX);
    }

    {
        flash_buffer_clear();
        if (flash_check(0, DISTANCE_PAGE_INDEX))
        {
            flash_erase_page(0, DISTANCE_PAGE_INDEX);
        }
        flash_union_buffer[0].float_type = change_point_distance;
        flash_union_buffer[1].float_type = cone_change_point_distance;
        flash_union_buffer[2].float_type = element_change_point_distance;

        flash_union_buffer[3].float_type = course1_point_range_distance;
        flash_union_buffer[4].float_type = course23_point_range_distance;
        flash_union_buffer[5].float_type = element_range_distance;
        flash_write_page_from_buffer(0, DISTANCE_PAGE_INDEX);
    }

    {
        flash_buffer_clear();
        if (flash_check(0, COURSE2_PAGE_INDEX))
        {
            flash_erase_page(0, COURSE2_PAGE_INDEX);
        }
        flash_union_buffer[0].uint8_type = cone_number;
        flash_write_page_from_buffer(0, COURSE2_PAGE_INDEX);
    }

    {
        flash_buffer_clear();
        if (flash_check(0, COURSE3_PAGE_INDEX))
        {
            flash_erase_page(0, COURSE3_PAGE_INDEX);
        }
        flash_union_buffer[0].uint8_type = bridge_point_order;
        flash_union_buffer[1].uint8_type = bumpy_point_order;
        flash_union_buffer[2].uint8_type = lawn_point_order;
        flash_union_buffer[3].uint8_type = slope_point_order;
        flash_union_buffer[4].uint8_type = course3_first_turn_about_order;
        flash_union_buffer[5].uint8_type = course3_second_turn_about_order;
        flash_union_buffer[6].uint8_type = fixed_threshold;
        flash_union_buffer[7].uint8_type = start_search_line;
        flash_union_buffer[8].float_type = target_mt9v03x_journey;
        flash_write_page_from_buffer(0, COURSE3_PAGE_INDEX);
    }
}

void read_flash_data(void)
{
    printf("reading flash start\n");

    if (flash_check(0, FLAG_PAGE_INDEX))
    {
        flash_buffer_clear();
        flash_read_page_to_buffer(0, FLAG_PAGE_INDEX);

        total_points_num = flash_union_buffer[0].uint8_type;
        current_course = flash_union_buffer[1].int8_type;
    }

    if (flash_check(0, POINTS_COORDINATE_PAGE_INDEX))
    {
        flash_buffer_clear();
        flash_read_page_to_buffer(0, POINTS_COORDINATE_PAGE_INDEX);
        printf("reading points coordinate\n");

#if STORAGE_MODE == 1
        for (uint8 i = 0; i < total_points_num; i++)
        {
            points_order[i].lat = flash_union_buffer[i * 2].uint32_type * 1.0 / 1000000.0000;
            points_order[i].lon = flash_union_buffer[i * 2 + 1].uint32_type * 1.0 / 1000000.0000;
            printf("%.6f\t", points_order[i].lat);
            printf("%.6f\n", points_order[i].lon);
            printf("successful\n");
        }
#elif STORAGE_MODE == 2
        for (uint8 i = 0; i < total_points_num; i++)
        {
            save_pointer1 = (uint32 *)&flash_read_data1;
            *save_pointer1 = flash_union_buffer[i * 4 + 0].uint32_type;
            *(++save_pointer1) = flash_union_buffer[i * 4 + 1].uint32_type;

            save_pointer2 = (uint32 *)&flash_read_data2;
            *save_pointer2 = flash_union_buffer[i * 4 + 2].uint32_type;
            *(++save_pointer2) = flash_union_buffer[i * 4 + 3].uint32_type;

            points_order[i].lat = flash_read_data1;
            points_order[i].lon = flash_read_data2;

            printf("\r\n读取的数据(第%d次):%.20f,%.20f\r\n", (i + 1), flash_read_data1, flash_read_data2);
            flash_read_data1 = 0;
            flash_read_data2 = 0;
            printf("%.6f\t", points_order[i].lat);
            printf("%.6f\n", points_order[i].lon);
        }
#elif STORAGE_MODE == 3
        for (uint8 i = 0; i < preset_point_num; i++)
        {
            save_pointer1 = (uint32 *)&flash_read_data1;
            *save_pointer1 = flash_union_buffer[i * 4 + 0].uint32_type;
            *(++save_pointer1) = flash_union_buffer[i * 4 + 1].uint32_type;

            save_pointer2 = (uint32 *)&flash_read_data2;
            *save_pointer2 = flash_union_buffer[i * 4 + 2].uint32_type;
            *(++save_pointer2) = flash_union_buffer[i * 4 + 3].uint32_type;

            preset_path[i].lat = flash_read_data1;
            preset_path[i].lon = flash_read_data2;

            printf("\r\n读取的数据(第%d次):%.20f,%.20f\r\n", (i + 1), flash_read_data1, flash_read_data2);
            flash_read_data1 = 0;
            flash_read_data2 = 0;
            printf("%.6f\t", preset_path[i].lat);
            printf("%.6f\n", preset_path[i].lon);
        }

#endif
    }

    if (flash_check(0, DIRECTION_PID_PAGE_INDEX))
    {
        flash_buffer_clear();
        flash_read_page_to_buffer(0, DIRECTION_PID_PAGE_INDEX);

        speed_pid.kp = flash_union_buffer[0].float_type;
        speed_pid.ki = flash_union_buffer[1].float_type;
        speed_pid.kd = flash_union_buffer[2].float_type;

        mt9v03x_steer_pid.kp = flash_union_buffer[3].float_type;
        mt9v03x_steer_pid.kd = flash_union_buffer[4].float_type;

        azimuth_yaw_steer_pid.kp = flash_union_buffer[5].float_type;
        azimuth_yaw_steer_pid.kd = flash_union_buffer[6].float_type;

        pure_imu_steer_pid.kp = flash_union_buffer[7].float_type;
        pure_imu_steer_pid.kd = flash_union_buffer[8].float_type;
    }

    if (flash_check(0, MOTOR_DUTY_PAGE_INDEX))
    {
        flash_buffer_clear();
        flash_read_page_to_buffer(0, MOTOR_DUTY_PAGE_INDEX);

        course1_far_point_spacing_speed = flash_union_buffer[0].int16_type;
        course2_far_point_spacing_speed = flash_union_buffer[1].int16_type;
        course3_far_point_spacing_speed = flash_union_buffer[2].int16_type;
        veer_speed = flash_union_buffer[3].int16_type;
        cone_speed = flash_union_buffer[4].int16_type;
        course2_start_speed = flash_union_buffer[5].int16_type;
        bridge_speed = flash_union_buffer[6].int16_type;
        bumpy_speed = flash_union_buffer[7].int16_type;
        slope_speed = flash_union_buffer[8].int16_type;
        element_basic_speed = flash_union_buffer[9].int16_type;
        far_speed_stride = flash_union_buffer[10].int16_type;
    }

    if (flash_check(0, DISTANCE_PAGE_INDEX))
    {
        flash_buffer_clear();
        flash_read_page_to_buffer(0, DISTANCE_PAGE_INDEX);

        change_point_distance = flash_union_buffer[0].float_type;
        cone_change_point_distance = flash_union_buffer[1].float_type;
        element_change_point_distance = flash_union_buffer[2].float_type;

        course1_point_range_distance = flash_union_buffer[3].float_type;
        course23_point_range_distance = flash_union_buffer[4].float_type;
        element_range_distance = flash_union_buffer[5].float_type;
    }

    if (flash_check(0, COURSE2_PAGE_INDEX))
    {
        flash_buffer_clear();
        flash_read_page_to_buffer(0, COURSE2_PAGE_INDEX);

        cone_number = flash_union_buffer[0].uint8_type;
    }

    if (flash_check(0, COURSE3_PAGE_INDEX))
    {
        flash_buffer_clear();
        flash_read_page_to_buffer(0, COURSE3_PAGE_INDEX);

        bridge_point_order = flash_union_buffer[0].uint8_type;
        bumpy_point_order = flash_union_buffer[1].uint8_type;
        lawn_point_order = flash_union_buffer[2].uint8_type;
        slope_point_order = flash_union_buffer[3].uint8_type;
        course3_first_turn_about_order = flash_union_buffer[4].uint8_type;
        course3_second_turn_about_order = flash_union_buffer[5].uint8_type;
        fixed_threshold = flash_union_buffer[6].uint8_type;
        start_search_line = flash_union_buffer[7].uint8_type;
        target_mt9v03x_journey = flash_union_buffer[8].float_type;
    }

    printf("reading flash end\n");
}

void clear_flash_data(void)
{
    int i;
    for (i = 0; i <= 11; i++)
    {
        flash_erase_page(0, i);
    }
}

void check_flash_page_data_exist(void)
{
    int flag = 0; // 显示所有页面都不存在的标志位
    ips200_show_string(0, 6 * 16, "page content existing:");

    if (flash_check(0, POINTS_COORDINATE_PAGE_INDEX)) // 判断Flash是否有数据 : 有数据返回1，无数据返回0
    {
        ips200_show_string(0, 7 * 16, "points coordinate page exist");
        flag = 1;
    }
    if (flash_check(0, FLAG_PAGE_INDEX))
    {
        ips200_show_string(0, 8 * 16, "flag page exist");
        flag = 1;
    }
    if (flash_check(0, DIRECTION_PID_PAGE_INDEX))
    {
        ips200_show_string(0, 9 * 16, "direction pd page exist");
        flag = 1;
    }
    if (flash_check(0, MOTOR_DUTY_PAGE_INDEX))
    {
        ips200_show_string(0, 10 * 16, "motor duty page exist");
        flag = 1;
    }
    if (flash_check(0, DISTANCE_PAGE_INDEX))
    {
        ips200_show_string(0, 10 * 16, "distance page exist");
        flag = 1;
    }
    if (flash_check(0, COURSE2_PAGE_INDEX))
    {
        ips200_show_string(0, 11 * 16, "course2 page exist");
        flag = 1;
    }
    if (flash_check(0, COURSE3_PAGE_INDEX))
    {
        ips200_show_string(0, 12 * 16, "course3 page exist");
        flag = 1;
    }
    if (flag == 0)
    {
        ips200_show_string(0, 13 * 16, "none");
    }
}

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                     遥控                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

gpio_pin_enum x6f_pin_map[6] = {X6F_CH1, X6F_CH2, X6F_CH3, X6F_CH4, X6F_CH5, X6F_CH6};
int16 x6f_count[6]; // 各通道高电平计数变量
int16 x6f_out[6];   // 各通道高电平计数输出
void x6f_scan(void) // 通道扫描
{
    for (int i = 0; i < 6; i++)
    {
        if (gpio_get_level(x6f_pin_map[i]))
        {
            x6f_count[i]++;
        }
        else if (x6f_count[i] > 0)
        {
            x6f_out[i] = x6f_count[i];
            x6f_count[i] = 0;
        }
    }
}

volatile int flag_car_stop = 1;       // 0表示运动   1表示停止（默认）
volatile int flag_remote_control = 0; // 0表示不遥控   1表示遥控（默认）
int servo_value = 0, motor_value = 0; // 仅remote_control（）函数使用
void remote_control(void)             // 比赛直接把遥控函数关了
{
#if DEBUG_SPEED == 0
    if (flag_remote_control && !flag_car_stop)
    {
        // 电机部分 （调试 闭环速度环的时候 不要打开 电机部分遥控代码）
        if (x6f_out[0] <= 140 && x6f_out[0] != 0)
        {
            motor_value = 3000 * (140 - x6f_out[0]) / 40;
        }
        else if (x6f_out[0] >= 160)
        {
            motor_value = -3000 * (x6f_out[0] - 160) / 40;
        }
        else
        {
            motor_value = 0;
        }
        motor_output(motor_value);

        // 舵机控制部分
        if (x6f_out[1] < 140 && x6f_out[1] != 0)
        {
            servo_value = STEER_MID_DUTY + STEER_RANGE * (140 - x6f_out[1]) / 40;
        }
        else if (x6f_out[1] > 160)
        {
            servo_value = STEER_MID_DUTY - STEER_RANGE * (x6f_out[1] - 160) / 40;
        }
        else
        {
            servo_value = STEER_MID_DUTY;
        }
        pwm_set_duty(SERVO_MOTOR_PWM, servo_value);
    }
    // 闭环高速状况下急停伤车模也有可能炸驱动，所以遇到突发状况进行阶段减速停车
    if (x6f_out[3] > 135 && x6f_out[3] <= 155)
    {
        target_speed = 150;
    }
    else if (x6f_out[3] > 155 && x6f_out[3] <= 200)
    {
        target_speed = 50;
    }

#endif

    if (x6f_out[5] > 150)
        flag_remote_control = 1;
    else
        flag_remote_control = 0;
    if (x6f_out[2] > 145)
        flag_car_stop = 0;
    else
        flag_car_stop = 1;
}

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                     imu                                      *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/
/*万向发车逻辑执行完之后：
若车模静止：quat.yaw 保持为 departure_azimuth。
若车模移动：quat.yaw 在 departure_azimuth 基础上动态变化，反映实际航向。
四元数计算出的角度范围  roll-180°~180° pitch-90°~90° yaw-180°~180°	*/
#if 1
float quaternion_yaw_rate_rad_s = 0.0f;
quaternion quat = {
    .q0 = 1.0f,
    .q1 = 0.0f,
    .q2 = 0.0f,
    .q3 = 0.0f,
    .beta = BETA_DEF,
    .zeta = ZETA_DEF,
    .dt = 1.0f / SAMPLE_RATE};
// 将欧拉角（单位：度）转换为四元数
void euler_to_quaternion(float roll_deg, float pitch_deg, float yaw_deg)
{
    // 在欧拉角转四元数的代码中乘以0.5（即除以2）是??四元数数学的本质要求??，这与四元数表示旋转的数学原理密切相关。
    float roll = roll_deg * RAD_PER_DEG * 0.5f;
    float pitch = pitch_deg * RAD_PER_DEG * 0.5f;
    float yaw = yaw_deg * RAD_PER_DEG * 0.5f;

    float cr = cosf(roll);
    float sr = sinf(roll);
    float cp = cosf(pitch);
    float sp = sinf(pitch);
    float cy = cosf(yaw);
    float sy = sinf(yaw);

    quat.q0 = cr * cp * cy + sr * sp * sy;
    quat.q1 = sr * cp * cy - cr * sp * sy;
    quat.q2 = cr * sp * cy + sr * cp * sy;
    quat.q3 = cr * cp * sy - sr * sp * cy;
}

float inv_sqrt(float x)
{
    float halfx = 0.5f * x;
    float y = x;
    long i = *(long *)&y;
    i = 0x5F3759DF - (i >> 1);
    y = *(float *)&i;
    y = y * (1.5f - (halfx * y * y));
    return y;
}

void quaternion_init(void)
{
    quat.q0 = 1.0f;
    quat.q1 = quat.q2 = quat.q3 = 0.0f;
    quat.beta = BETA_DEF;
    quat.zeta = ZETA_DEF;
}

void quaternion_update(void)
{
    // 获取传感器数据
    static float gx, gy, gz;
    static float ax, ay, az;

    // 读取陀螺仪并转换单位（度/秒 -> 弧度/秒）
    gx = imu660ra_gyro_transition(imu660ra_gyro_x / 10 * 10) * DEG_TO_RAD;
    gy = imu660ra_gyro_transition(imu660ra_gyro_y / 10 * 10) * DEG_TO_RAD;
    gz = imu660ra_gyro_transition(imu660ra_gyro_z / 10 * 10) * DEG_TO_RAD;

    // 读取加速度计并归一化（单位：g）
    ax = imu660ra_acc_transition(imu660ra_acc_x);
    ay = imu660ra_acc_transition(imu660ra_acc_y);
    az = imu660ra_acc_transition(imu660ra_acc_z);

    // 计算加速度计模长（判断是否静止）
    float acc_magnitude = sqrtf(ax * ax + ay * ay + az * az);

    // 动态调整 beta
    if (fabs(acc_magnitude - 1.0f) < 0.1f)
    { // 静止状态
        quat.beta = 0.5f;
    }
    else
    { // 运动状态
        quat.beta = 0.1f;
    }

    // 加速度计归一化
    float recip_norm = inv_sqrt(ax * ax + ay * ay + az * az);
    ax *= recip_norm;
    ay *= recip_norm;
    az *= recip_norm;

    // 计算重力向量与当前姿态的误差
    float vx = 2.0f * (quat.q1 * quat.q3 - quat.q0 * quat.q2);
    float vy = 2.0f * (quat.q0 * quat.q1 + quat.q2 * quat.q3);
    float vz = quat.q0 * quat.q0 - quat.q1 * quat.q1 - quat.q2 * quat.q2 + quat.q3 * quat.q3;

    // 误差向量
    float ex = ay * vz - az * vy;
    float ey = az * vx - ax * vz;
    float ez = ax * vy - ay * vx;

    // 积分误差补偿
    if (quat.beta > 0)
    {
        ex *= quat.beta;
        ey *= quat.beta;
        ez *= quat.beta;
        gx += ex;
        gy += ey;
        gz += ez;
    }

    // quat.yaw uses clockwise-positive navigation convention, opposite to gyro Z sign here.
    quaternion_yaw_rate_rad_s = -gz;

    // 四元数积分
    float q0 = quat.q0;
    float q1 = quat.q1;
    float q2 = quat.q2;
    float q3 = quat.q3;

    gx *= 0.5f * quat.dt;
    gy *= 0.5f * quat.dt;
    gz *= 0.5f * quat.dt;

    quat.q0 += (-q1 * gx - q2 * gy - q3 * gz);
    quat.q1 += (q0 * gx + q2 * gz - q3 * gy);
    quat.q2 += (q0 * gy - q1 * gz + q3 * gx);
    quat.q3 += (q0 * gz + q1 * gy - q2 * gx);

    // 归一化
    recip_norm = inv_sqrt(quat.q0 * quat.q0 + quat.q1 * quat.q1 +
                          quat.q2 * quat.q2 + quat.q3 * quat.q3);
    quat.q0 *= recip_norm;
    quat.q1 *= recip_norm;
    quat.q2 *= recip_norm;
    quat.q3 *= recip_norm;

    // 转换为欧拉角
    quat.roll = atan2f(q0 * q1 + q2 * q3, 0.5f - q1 * q1 - q2 * q2) * (1 / DEG_TO_RAD);
    quat.pitch = asinf(-2.0f * (q1 * q3 - q0 * q2)) * (1 / DEG_TO_RAD);
    quat.yaw = atan2f(-(q1 * q2 + q0 * q3), 0.5f - q2 * q2 - q3 * q3) * (1 / DEG_TO_RAD);

    // 弧度转角度 静止时，最后数据会稳定在这些值，所以减去这些值
    quat.roll -= 0.4;
    quat.pitch -= 1.5;
    quat.yaw -= 0;
}

quaternion *get_euler_angles(void)
{
    return &quat;
}
#endif

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                                   初始化                                     *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

/****************************** 跑车参数 ******************************/
int16 course1_far_point_spacing_speed;
int16 course2_far_point_spacing_speed;
int16 course3_far_point_spacing_speed;

int16 veer_speed;

int16 cone_speed;
int16 course2_start_speed;

int16 bridge_speed;
int16 bumpy_speed;
int16 slope_speed;

int16 element_basic_speed;

float change_point_distance;
float cone_change_point_distance;
float element_change_point_distance;

float course1_point_range_distance;
float course23_point_range_distance;
float element_range_distance;

void main_control_variables_init(void)
{
    current_course = 1;
    preset_point_num = 3; // 1： 3  2: 13  3 : 10

    cone_number = 5;
    far_speed_stride = 10;
    veer_speed = 60;

    course1_far_point_spacing_speed = 200; // 500

    course2_far_point_spacing_speed = 200; // 400
    course2_start_speed = 200;             // 320
    cone_speed = 120;                      // 120

    course3_far_point_spacing_speed = 100; // 200 380  ：：250
    bridge_speed = 70;
    bumpy_speed = 70;
    slope_speed = 70;
    element_basic_speed = 100; // 200 250

    change_point_distance = 2; // 科一科二为2  科三为3(已经在切点函数设置,所以此变量置2不用变)
    cone_change_point_distance = 1;
    element_change_point_distance = 1;

    course1_point_range_distance = 6;
    course23_point_range_distance = 5;
    element_range_distance = 4;

    fixed_threshold = 254;
    start_search_line = 1;

    bridge_point_order = 3;
    bumpy_point_order = 7;
    lawn_point_order = 6;
    slope_point_order = 1;
    course3_first_turn_about_order = 5;
    // course3_second_turn_about_order = 6; // 没用到，懒得删

    /* 1 复合字面量 语法：(type){初始化值}
      作用：允许直接在代码中创建一个匿名的（未命-名）结构体、数组等类型的实例。
      2 指定初始化器 语法：.成员名 = 值
      作用:允许通过成员名称显式初始化结构体或数组的特定字段，且可以不按定义顺序初始化，未指定的成员默认初始化为零。 */
    azimuth_yaw_steer_pid = (pid_struct){
        .kp = 6.0f, // 显式标记为 float
        .ki = 0.0f,
        .kd = 4.0f}; // imu+gps配合导航1角度差方向环pd
    pure_imu_steer_pid = (pid_struct){
        .kp = 10.0f,
        .ki = 0.0f,
        .kd = 8.0f};
    mt9v03x_steer_pid = (pid_struct){
        .kp = 7.0f,
        .ki = 0.0f,
        .kd = 40.0f}; // 镜头方向环pd
    speed_pid = (pid_struct){
        .kp = 14.0f,
        .ki = 0.24f,
        .kd = 24.0f}; // 速度环pi
    {
        // 20ms
        // 4000pwm之前都可以使用这一套参数 speed_pid kp : 20 ki : 0.3 kd : 37；
        // 4000pwm之后，上下抖动太大且车轮转速太快，有点可怕，参数不好调
        // speed_pid kp : 20 ki : 0.3 kd : 37 target_speed 100 130 160 : 1000 1200 1400pwm
        // speed_pid kp : 20 ki : 0.3 kd : 37 target_speed 190 220 250 : 1800 2000 2200pwm
        // speed_pid kp : 18 ki : 0.4 kd : 32 target_speed 250 280 310 : 2300 2500 2700pwm
        // speed_pid kp : 18 ki : 0.4 kd : 32 target_speed 340 370 400 : 2900 3100 3300pwm
        // speed_pid kp : 18 ki : 0.3 kd : 34 target_speed 430 460 490 : 3300 3500 3700pwm

        // 空载 speed_pid kp : 14 ki : 0.24 kd : 24
        // target_speed 200 250 300 - 400 450 500 : 1900 2200 2500 - 3200 3400 3800
        // 490时有500的范围震荡（3500--4000）

        // 下地 speed_pid kp : 14 ki : 0.24 kd : 24 可以跑 target_speed : 40--300
    }
#if PRESET_OR_NOT == 0
    temp_point_num = total_points_num;
    for (int i = 0; i < temp_point_num; i++)
    {
        temp_points[i] = points_order[i];
    }
#elif PRESET_OR_NOT == 1
    temp_point_num = preset_point_num;
    for (int i = 0; i < temp_point_num; i++)
    {
        temp_points[i] = preset_path[i];
    }
#endif
}

uint8 flag_buzzer_ring = 0;
uint8 buzzer_count = 0;
void buzzer_check(void)
{
    if (flag_buzzer_ring == 1 && buzzer_count < 20) // 20 * 5 = 0.1s
    {
        gpio_set_level(BUZZER_PIN, 1); // P33_10
        buzzer_count++;
    }
    else if (flag_buzzer_ring == 2 && buzzer_count < 100) // 100 * 5 = 0.5s
    {
        gpio_set_level(BUZZER_PIN, 1); // P33_10
        buzzer_count++;
    }
    else
    {
        gpio_set_level(BUZZER_PIN, 0); // P33_10
        flag_buzzer_ring = 0;
        buzzer_count = 0;
    }
}
void servo_init(void)
{
    pwm_init(SERVO_MOTOR_PWM, SERVO_MOTOR_FREQ, STEER_MID_DUTY); // P33_9
}

void key_led_init(void)
{
    gpio_init(KEY1, GPI, GPIO_HIGH, GPI_PULL_UP); // P20_6
    gpio_init(KEY2, GPI, GPIO_HIGH, GPI_PULL_UP); // P20_7
    gpio_init(KEY3, GPI, GPIO_HIGH, GPI_PULL_UP); // P11_2
    gpio_init(KEY4, GPI, GPIO_HIGH, GPI_PULL_UP); // P11_3

    gpio_init(LED1, GPO, GPIO_HIGH, GPO_PUSH_PULL); // P20_9
    gpio_init(LED2, GPO, GPIO_HIGH, GPO_PUSH_PULL); // P20_8
    gpio_init(LED3, GPO, GPIO_HIGH, GPO_PUSH_PULL); // P21_5
    gpio_init(LED4, GPO, GPIO_HIGH, GPO_PUSH_PULL); // P21_4

    gpio_init(SWITCH1, GPI, GPIO_HIGH, GPI_FLOATING_IN); // P33_11
    gpio_init(SWITCH2, GPI, GPIO_HIGH, GPI_FLOATING_IN); // P33_12
}

void bldc_init(void) // 无刷的电机和编码器通道初始化、使用一组即可
{
    // pwm_init(PWM_CH1, 1000, 0);                        // P02_5
    // gpio_init(DIR_CH1, GPO, GPIO_HIGH, GPO_PUSH_PULL); // P02_4

    pwm_init(PWM_CH2, 1000, 0);                        // P02_7
    gpio_init(DIR_CH2, GPO, GPIO_HIGH, GPO_PUSH_PULL); // P02_6
}

void encoder_init(void)
{
    // encoder_dir_init(ENCODER1_TIM, ENCODER1_PLUS, ENCODER1_DIR); // P33_7 P33_6
    encoder_dir_init(ENCODER2_TIM, ENCODER2_PLUS, ENCODER2_DIR); // P10_3 P10_1
}

void remote_init(void)
{
    gpio_init(X6F_CH1, GPI, GPIO_LOW, GPI_PULL_UP);
    gpio_init(X6F_CH2, GPI, GPIO_LOW, GPI_PULL_UP);
    gpio_init(X6F_CH3, GPI, GPIO_LOW, GPI_PULL_UP);
    gpio_init(X6F_CH4, GPI, GPIO_LOW, GPI_PULL_UP);
    gpio_init(X6F_CH5, GPI, GPIO_LOW, GPI_PULL_UP);
    gpio_init(X6F_CH6, GPI, GPIO_LOW, GPI_PULL_UP);
}

seekfree_assistant_oscilloscope_struct oscilloscope_data;
void zf_assistant_oscilloscope_init(void)
{
    // 设置逐飞助手使用DEBUG串口进行收发
    seekfree_assistant_interface_init(SEEKFREE_ASSISTANT_DEBUG_UART);
    oscilloscope_data.data[0] = 0;
    oscilloscope_data.channel_num = 1; // 通道数量最大为8个
}

void car_init(void)
{
    main_control_variables_init();

    servo_init();
    bldc_init();
    encoder_init();
    read_flash_data();

    ips200_set_dir(IPS200_PORTAIT);
    ips200_set_color(RGB565_WHITE, RGB565_BLACK); // 字体颜色 背景颜色
    ips200_init(IPS200_TYPE);

    mt9v03x_init();
    gnss_init(TAU1201);
    imu660ra_init();
    quaternion_init();

    remote_init();
    key_led_init();
    gpio_init(BUZZER_PIN, GPO, GPIO_LOW, GPO_PUSH_PULL);
    // clear_flash_data();

#if ZF_OSCILLOSCOPE
    zf_assistant_oscilloscope_init();
#endif

    do
    { // 仅执行一次
        start_azimuth = get_two_points_distance(points_order[0].lat, points_order[0].lon, points_order[1].lat, points_order[1].lon);
    } while (0);

    flag_buzzer_ring = 1;
}
