
#include "zf_common_headfile.h"

/*整体按键调参逻辑是按下 按键3+，按键4-；
整体的流程是：gps采点→按键应用点位偏差矫正+矫正路径→点位存入flash→发车*/

uint8 parameter_index = 1;
uint8 flag_operate_lat = 1;
int16 far_speed_stride = 5; // 按键调整远距离速度时的步长

void key_operate_parameter_index(void) // 辅助函数
{
    if (flag_key1)
    {
        parameter_index += 1;
        flag_key1 = 0;
    }
    if (flag_key2)
    {
        parameter_index -= 1;
        flag_key2 = 0;
    }
}
// 开关状态变量&上一次开关状态变量
uint8 key1_state = 1, key2_state = 1, key3_state = 1, key4_state = 1;
uint8 key1_state_last = 0, key2_state_last = 0, key3_state_last = 0, key4_state_last = 0;
void key_status(void)
{
    // 保存按键状态
    key1_state_last = key1_state;
    key2_state_last = key2_state;
    key3_state_last = key3_state;
    key4_state_last = key4_state;

    // 读取当前按键状态
    key1_state = gpio_get_level(KEY1);
    key2_state = gpio_get_level(KEY2);
    key3_state = gpio_get_level(KEY3);
    key4_state = gpio_get_level(KEY4);

    if (key1_state && !key1_state_last)
    {
        flag_key1 = 1;
    }
    if (key2_state && !key2_state_last)
    {
        flag_key2 = 1;
    }
    if (key3_state && !key3_state_last)
    {
        flag_key3 = 1;
    }
    if (key4_state && !key4_state_last)
    {
        flag_key4 = 1;
    }
}

float error_latitude = 0;
float error_longitude = 0;
void key_operation()
{
    if (gpio_get_level(SWITCH1) && gpio_get_level(SWITCH2)) // 双拨码开关在下表示执行按键操作
    {
        /******************************************* *******************************************/
        /************************************ operate flash ************************************/
        /******************************************* *******************************************/
        if (current_index == INDEX_C21)
        {
            if (flag_key1)
            {
                check_flash_page_data_exist();
                flag_key1 = 0;
                flag_buzzer_ring = 1;
            }
            if (flag_key2)
            {
                clear_flash_data();
                flag_key2 = 0;
                flag_buzzer_ring = 1;
            }
            if (flag_key3)
            {
                save_flash_data();
                flag_key3 = 0;
                flag_buzzer_ring = 1;
            }
            if (flag_key4)
            {
                read_flash_data();
                flag_key4 = 0;
                flag_buzzer_ring = 1;
            }
        }
        /******************************************* *******************************************/
        /************************************ collect points ************************************/
        /******************************************* *******************************************/
        if (current_index == INDEX_A31)
        {
            if (flag_key4)
            {
                points_order[total_points_num].lat = gnss.latitude;
                points_order[total_points_num].lon = gnss.longitude;
                total_points_num++;

                flag_buzzer_ring = 1;
                flag_key4 = 0;
            }
        }
        /******************************************* *******************************************/
        /************************************ about mt9v03x ************************************/
        /******************************************* *******************************************/
        if (current_index == INDEX_A34)
        {
            key_operate_parameter_index();

            if (parameter_index == 1)
            {
                if (flag_key3)
                {
                    fixed_threshold += 5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    fixed_threshold -= 5;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 2)
            {
                if (flag_key3)
                {
                    mt9v03x_steer_pid.kp += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    mt9v03x_steer_pid.kp -= 0.5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 3)
            {
                if (flag_key3)
                {
                    mt9v03x_steer_pid.kd += 2.0;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    mt9v03x_steer_pid.kd -= 2.0;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 4)
            {
                if (flag_key3)
                {
                    start_search_line += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    start_search_line -= 1;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 5)
            {
                if (flag_key3)
                {
                    target_mt9v03x_journey += 50;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    target_mt9v03x_journey -= 50;
                    flag_key4 = 0;
                }
            }
        }
        /********************************************** **********************************************/
        /************************************ set flag parameter ************************************/
        /********************************************** **********************************************/
        if (current_index == INDEX_B31)
        {
            key_operate_parameter_index();

            if (parameter_index == 1)
            {
                if (flag_key3)
                {
                    current_course += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    current_course -= 1;
                    flag_key4 = 0;
                }
                if (current_course > 3)
                    current_course = 3;
                if (current_course < 0)
                    current_course = 0;
            }
            if (parameter_index == 2) // 比赛时不用遥控器，按键控制是否发车
            {
                if (flag_key3)
                {
                    flag_car_stop = 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    flag_car_stop = 0;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 3) // 比赛时不用遥控器，按键控制是否遥控
            {
                if (flag_key3)
                {
                    flag_remote_control = 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    flag_remote_control = 0;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 4)
            {
                if (flag_key3)
                {
                    flag_gimbal_departure = 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    flag_gimbal_departure = 0;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 5)
            {
                if (flag_key3)
                {
                    flag_menu_enable = 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    flag_menu_enable = 0;
                    flag_key4 = 0;
                    ips200_clear();
                }
            }
        }
        /********************************************** **********************************************/
        /**************************************** set speed ****************************************/
        /********************************************** **********************************************/
        if (current_index == INDEX_B32)
        {
            key_operate_parameter_index();

            if (parameter_index == 1)
            {
                if (flag_key3)
                {
                    course1_far_point_spacing_speed += far_speed_stride;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course1_far_point_spacing_speed -= far_speed_stride;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 2)
            {
                if (flag_key3)
                {
                    course2_far_point_spacing_speed += far_speed_stride;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course2_far_point_spacing_speed -= far_speed_stride;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 3)
            {
                if (flag_key3)
                {
                    course3_far_point_spacing_speed += far_speed_stride;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course3_far_point_spacing_speed -= far_speed_stride;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 4)
            {
                if (flag_key3)
                {
                    veer_speed += 5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    veer_speed -= 5;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 5)
            {
                if (flag_key3)
                {
                    course2_start_speed += 5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course2_start_speed -= 5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 6)
            {
                if (flag_key3)
                {
                    cone_speed += 5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    cone_speed -= 5;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 7)
            {
                if (flag_key3)
                {
                    bridge_speed += 5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    bridge_speed -= 5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 8)
            {
                if (flag_key3)
                {
                    bumpy_speed += 5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    bumpy_speed -= 5;
                    flag_key4 = 0;
                }
            }
        }
        if (parameter_index == 9)
        {
            if (flag_key3)
            {
                slope_speed += 5;
                flag_key3 = 0;
            }
            if (flag_key4)
            {
                slope_speed -= 5;
                flag_key4 = 0;
            }
        }
        if (parameter_index == 10)
        {
            if (flag_key3)
            {
                element_basic_speed += 5;
                flag_key3 = 0;
            }
            if (flag_key4)
            {
                element_basic_speed -= 5;
                flag_key4 = 0;
            }
        }
        if (parameter_index == 11)
        {
            if (flag_key3)
            {
                far_speed_stride += 5;
                flag_key3 = 0;
            }
            if (flag_key4)
            {
                far_speed_stride -= 5;
                flag_key4 = 0;
            }
        }

        /******************************************* *******************************************/
        /***********************************   set all pid   ***********************************/
        /******************************************* *******************************************/
        if (current_index == INDEX_B33)
        {
            key_operate_parameter_index();

            if (parameter_index == 1)
            {
                if (flag_key3)
                {
                    speed_pid.kp += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    speed_pid.kp -= 0.5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 2)
            {
                if (flag_key3)
                {
                    speed_pid.ki += 0.01;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    speed_pid.ki -= 0.01;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 3)
            {
                if (flag_key3)
                {
                    speed_pid.kd += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    speed_pid.kd -= 0.5;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 4)
            {
                if (flag_key3)
                {
                    azimuth_yaw_steer_pid.kp += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    azimuth_yaw_steer_pid.kp -= 0.5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 5)
            {
                if (flag_key3)
                {
                    azimuth_yaw_steer_pid.kd += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    azimuth_yaw_steer_pid.kd -= 0.5;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 6)
            {
                if (flag_key3)
                {
                    pure_imu_steer_pid.kp += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    pure_imu_steer_pid.kp -= 0.5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 7)
            {
                if (flag_key3)
                {
                    pure_imu_steer_pid.kd += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    pure_imu_steer_pid.kd -= 0.5;
                    flag_key4 = 0;
                }
            }
        }

        /********************************************** **********************************************/
        /*********************************** set course2 parameter ***********************************/
        /********************************************** **********************************************/
        if (current_index == INDEX_B34)
        {
            key_operate_parameter_index();

            if (parameter_index == 1)
            {
                if (flag_key3)
                {
                    cone_number += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    cone_number -= 1;
                    flag_key4 = 0;
                }
            }
        }
        /********************************************** **********************************************/
        /*********************************** set course3 parameter ***********************************/
        /********************************************** **********************************************/
        if (current_index == INDEX_B35)
        {
            key_operate_parameter_index();

            if (parameter_index == 1)
            {
                if (flag_key3)
                {
                    bridge_point_order += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    bridge_point_order -= 1;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 2)
            {
                if (flag_key3)
                {
                    bumpy_point_order += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    bumpy_point_order -= 1;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 3)
            {
                if (flag_key3)
                {
                    lawn_point_order += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    lawn_point_order -= 1;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 4)
            {
                if (flag_key3)
                {
                    slope_point_order += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    slope_point_order -= 1;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 5)
            {
                if (flag_key3)
                {
                    course3_first_turn_about_order += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course3_first_turn_about_order -= 1;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 6)
            {
                if (flag_key3)
                {
                    course3_second_turn_about_order += 1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course3_second_turn_about_order -= 1;
                    flag_key4 = 0;
                }
            }
        }
        /********************************************** **********************************************/
        /***********************************     set distance      ***********************************/
        /********************************************** **********************************************/
        if (current_index == INDEX_B36)
        {
            key_operate_parameter_index();

            if (parameter_index == 1)
            {
                if (flag_key3)
                {
                    change_point_distance += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    change_point_distance -= 0.5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 2)
            {
                if (flag_key3)
                {
                    cone_change_point_distance += 0.1;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    cone_change_point_distance -= 0.1;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 3)
            {
                if (flag_key3)
                {
                    element_change_point_distance += 0.2;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    element_change_point_distance -= 0.2;
                    flag_key4 = 0;
                }
            }

            if (parameter_index == 4)
            {
                if (flag_key3)
                {
                    course1_point_range_distance += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course1_point_range_distance -= 0.5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 5)
            {
                if (flag_key3)
                {
                    course23_point_range_distance += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    course23_point_range_distance -= 0.5;
                    flag_key4 = 0;
                }
            }
            if (parameter_index == 6)
            {
                if (flag_key3)
                {
                    element_range_distance += 0.5;
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
                    element_range_distance -= 0.5;
                    flag_key4 = 0;
                }
            }
        }
        /********************************************** **********************************************/
        /*************************************** regulate path ***************************************/
        /********************************************** **********************************************/
        if (current_index == INDEX_A33)
        {
            if (flag_key1)
            {
#if PRESET_OR_NOT == 0
                error_latitude = gnss.latitude - points_order[0].lat;
                error_longitude = gnss.longitude - points_order[0].lon;
#elif PRESET_OR_NOT == 1
                error_latitude = gnss.latitude - preset_path[0].lat;
                error_longitude = gnss.longitude - preset_path[0].lon;
#endif
                flag_key1 = 0;
                flag_buzzer_ring = 1;
            }
            if (flag_key2)
            {

#if PRESET_OR_NOT == 0
                for (int i = 0; i < total_points_num; i++)
                {
                    points_order[i].lat = points_order[i].lat + error_latitude;
                    points_order[i].lon = points_order[i].lon + error_longitude;
                }
#elif PRESET_OR_NOT == 1
                for (int i = 0; i < preset_point_num; i++)
                {
                    preset_path[i].lat = preset_path[i].lat + error_latitude;
                    preset_path[i].lon = preset_path[i].lon + error_longitude;
                }
#endif

                flag_key2 = 0;
                flag_buzzer_ring = 1;
            }

            if (flag_key3)
            {
                flag_operate_lat = 1;
                flag_key3 = 0;
            }
            if (flag_key4)
            {
                flag_operate_lat = 0;
                flag_key4 = 0;
            }
        }
    }

    if (!gpio_get_level(SWITCH1) && gpio_get_level(SWITCH2)) // 左上右下
    {
        if (current_index == INDEX_A33)
        {
            if (flag_key1)
            {
                point_need_adjust_order += 1;
                flag_key1 = 0;
            }
            if (flag_key2)
            {
                point_need_adjust_order -= 1;
                flag_key2 = 0;
            }

            if (flag_operate_lat == 1)
            {
                if (flag_key3)
                {

#if PRESET_OR_NOT == 0
                    points_order[point_need_adjust_order].lat += 0.000005;
#elif PRESET_OR_NOT == 1
                    preset_path[point_need_adjust_order].lat += 0.000005;
#endif
                    ips200_clear(); // 清屏,否则调整过的路径点连线都会显示
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
#if PRESET_OR_NOT == 0
                    points_order[point_need_adjust_order].lat -= 0.000005;
#elif PRESET_OR_NOT == 1
                    preset_path[point_need_adjust_order].lat -= 0.000005;
#endif
                    ips200_clear();
                    flag_key4 = 0;
                }
            }
            else if (flag_operate_lat == 0)
            {
                if (flag_key3)
                {
#if PRESET_OR_NOT == 0
                    points_order[point_need_adjust_order].lon += 0.000005;
#elif PRESET_OR_NOT == 1
                    preset_path[point_need_adjust_order].lon += 0.000005;
#endif
                    ips200_clear();
                    flag_key3 = 0;
                }
                if (flag_key4)
                {
#if PRESET_OR_NOT == 0
                    points_order[point_need_adjust_order].lon -= 0.000005;
#elif PRESET_OR_NOT == 1
                    preset_path[point_need_adjust_order].lon -= 0.000005;
#endif
                    ips200_clear();
                    flag_key4 = 0;
                }
            }
        }
    }
}

/*
111320     - 1
11132      - 0.1
1113       - 0.01
111        - 0.001
11         - 0.0001
1          - 0.00001
0.1        - 0.000001
*/