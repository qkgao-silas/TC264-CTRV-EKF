
#include "zf_common_headfile.h"

int flag_menu_enable = 1;
menu_index current_index = INDEX_ROOT;

/************************************ 链表菜单 ************************************/
const menu_node menu_nodes[MENU_NODE_COUNT] = {
    // 240 * 320
    /************************************ 根节点 ************************************/
    [INDEX_ROOT] = {// 初始化枚举值 INDEX_ROOT 对应的数组元素
                    .layer = MENU_LAYER_ROOT,
                    .parent = INDEX_ROOT, // 设置根节点的父节点指向自己
                    .prev = INDEX_ROOT,
                    .next = INDEX_ROOT,
                    .first_child = INDEX_A1,
                    .display = display_root},

    /************************************ 第一层菜单（环形链表） ************************************/
    [INDEX_A1] = {// [INDEX_A1] 是合法的 C 语言指定初始化语法，用于初始化数组的特定位置。
                  .layer = MENU_LAYER_1,
                  .parent = INDEX_A1, // 按道理父节点应该为INDEX_ROOT,但是如果按错又要显示欢迎界面,为了高效把父节点改成自己
                  .prev = INDEX_C1,
                  .next = INDEX_B1,
                  .first_child = INDEX_A21,
                  .display = function_a1},
    [INDEX_B1] = {//
                  .layer = MENU_LAYER_1,
                  .parent = INDEX_B1,
                  .prev = INDEX_A1,
                  .next = INDEX_C1,
                  .first_child = INDEX_B21,
                  .display = function_b1},
    [INDEX_C1] = {//
                  .layer = MENU_LAYER_1,
                  .parent = INDEX_C1,
                  .prev = INDEX_B1,
                  .next = INDEX_A1,
                  .first_child = INDEX_C21,
                  .display = function_c1},

    /************************************ 第二层菜单（环形链表） ************************************/
    [INDEX_A21] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_A1,
                   .prev = INDEX_A25,
                   .next = INDEX_A22,
                   .first_child = INDEX_A31,
                   .display = function_a21},
    [INDEX_A22] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_A1,
                   .prev = INDEX_A21,
                   .next = INDEX_A23,
                   .first_child = INDEX_A32,
                   .display = function_a22},
    [INDEX_A23] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_A1,
                   .prev = INDEX_A22,
                   .next = INDEX_A24,
                   .first_child = INDEX_A33,
                   .display = function_a23},
    [INDEX_A24] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_A1,
                   .prev = INDEX_A23,
                   .next = INDEX_A25,
                   .first_child = INDEX_A34,
                   .display = function_a24},
    [INDEX_A25] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_A1,
                   .prev = INDEX_A24,
                   .next = INDEX_A21,
                   .first_child = INDEX_A35,
                   .display = function_a25},

    [INDEX_B21] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_B1,
                   .prev = INDEX_B26,
                   .next = INDEX_B22,
                   .first_child = INDEX_B31,
                   .display = function_b21},
    [INDEX_B22] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_B1,
                   .prev = INDEX_B21,
                   .next = INDEX_B23,
                   .first_child = INDEX_B32,
                   .display = function_b22},
    [INDEX_B23] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_B1,
                   .prev = INDEX_B22,
                   .next = INDEX_B24,
                   .first_child = INDEX_B33,
                   .display = function_b23},
    [INDEX_B24] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_B1,
                   .prev = INDEX_B23,
                   .next = INDEX_B25,
                   .first_child = INDEX_B34,
                   .display = function_b24},
    [INDEX_B25] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_B1,
                   .prev = INDEX_B24,
                   .next = INDEX_B26,
                   .first_child = INDEX_B35,
                   .display = function_b25},
    [INDEX_B26] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_B1,
                   .prev = INDEX_B25,
                   .next = INDEX_B21,
                   .first_child = INDEX_B36,
                   .display = function_b26},

    [INDEX_C21] = {//
                   .layer = MENU_LAYER_2,
                   .parent = INDEX_C1,
                   .prev = INDEX_C21,
                   .next = INDEX_C21,
                   .first_child = INDEX_C21, // 最后一层的孩子节点指向自己
                   .display = function_c21},

    /************************************ 第三层菜单（环形链表） ************************************/
    [INDEX_A31] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_A21,
                   .prev = INDEX_A35,
                   .next = INDEX_A32,
                   .first_child = INDEX_A31, // 最后一层的孩子节点指向自己
                   .display = function_a31},
    [INDEX_A32] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_A22,
                   .prev = INDEX_A31,
                   .next = INDEX_A33,
                   .first_child = INDEX_A32,
                   .display = function_a32},
    [INDEX_A33] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_A23,
                   .prev = INDEX_A32,
                   .next = INDEX_A34,
                   .first_child = INDEX_A33,
                   .display = function_a33},
    [INDEX_A34] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_A24,
                   .prev = INDEX_A33,
                   .next = INDEX_A35,
                   .first_child = INDEX_A34,
                   .display = function_a34},
    [INDEX_A35] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_A24,
                   .prev = INDEX_A34,
                   .next = INDEX_A31,
                   .first_child = INDEX_A35,
                   .display = function_a35},

    [INDEX_B31] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_B21,
                   .prev = INDEX_B36,
                   .next = INDEX_B32,
                   .first_child = INDEX_B31,
                   .display = function_b31},
    [INDEX_B32] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_B22,
                   .prev = INDEX_B31,
                   .next = INDEX_B33,
                   .first_child = INDEX_B32,
                   .display = function_b32},
    [INDEX_B33] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_B23,
                   .prev = INDEX_B32,
                   .next = INDEX_B34,
                   .first_child = INDEX_B33,
                   .display = function_b33},
    [INDEX_B34] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_B24,
                   .prev = INDEX_B33,
                   .next = INDEX_B35,
                   .first_child = INDEX_B34,
                   .display = function_b34},
    [INDEX_B35] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_B25,
                   .prev = INDEX_B34,
                   .next = INDEX_B36,
                   .first_child = INDEX_B35,
                   .display = function_b35},
    [INDEX_B36] = {//
                   .layer = MENU_LAYER_3,
                   .parent = INDEX_B26,
                   .prev = INDEX_B35,
                   .next = INDEX_B31,
                   .first_child = INDEX_B36,
                   .display = function_b36},
};

/******************************************* *******************************************/
/*************************************** 第一部分 ***************************************/
/******************************************* *******************************************/
void display_root(void)
{
    ips200_show_rgb565_image(0, 40, (const uint16 *)gCodeAuthorImage, 179, 240, 179, 240, 0);
    system_delay_ms(200);
    current_index = INDEX_A1;
    ips200_clear();
}
void function_a1(void) // car control --> gps + camera
{
    ips200_show_string(0, 0, "car control -->");
    ips200_show_string(0, 16 * 1, "regulate parameter");
    ips200_show_string(0, 16 * 2, "flash operation");
}
void function_b1(void) // regulate parameter
{
    ips200_show_string(0, 0, "car control");
    ips200_show_string(0, 16 * 1, "regulate parameter -->");
    ips200_show_string(0, 16 * 2, "flash operation");
}
void function_c1(void) // flash operation
{
    ips200_show_string(0, 0, "car control");
    ips200_show_string(0, 16 * 1, "regulate parameter");
    ips200_show_string(0, 16 * 2, "flash operation -->");
}

/******************************************* *******************************************/
/*************************************** 第二部分 ***************************************/
/******************************************* *******************************************/
void function_a21(void) // collect points
{
    ips200_show_string(0, 0, "collect points -->");
    ips200_show_string(0, 16 * 1, "display gps data");
    ips200_show_string(0, 16 * 2, "display & regulate path");
    ips200_show_string(0, 16 * 3, "display image");
    ips200_show_string(0, 16 * 4, "display points coordinate");
}
void function_a22(void) // display gps data
{
    ips200_show_string(0, 0, "collect points");
    ips200_show_string(0, 16 * 1, "display gps data -->");
    ips200_show_string(0, 16 * 2, "display & regulate path");
    ips200_show_string(0, 16 * 3, "display image");
    ips200_show_string(0, 16 * 4, "display points coordinate");
}
void function_a23(void) // display path & regulate path point
{
    ips200_show_string(0, 0, "collect points");
    ips200_show_string(0, 16 * 1, "display gps data");
    ips200_show_string(0, 16 * 2, "display & regulate path -->");
    ips200_show_string(0, 16 * 3, "display image");
    ips200_show_string(0, 16 * 4, "display points coordinate");
}
void function_a24(void) // display image & image data
{
    ips200_show_string(0, 0, "collect points");
    ips200_show_string(0, 16 * 1, "display gps data");
    ips200_show_string(0, 16 * 2, "display & regulate path");
    ips200_show_string(0, 16 * 3, "display image -->");
    ips200_show_string(0, 16 * 4, "display points coordinate");
}
void function_a25(void) // display collected path points coordinate
{
    ips200_show_string(0, 0, "collect points");
    ips200_show_string(0, 16 * 1, "display gps data");
    ips200_show_string(0, 16 * 2, "display & regulate path");
    ips200_show_string(0, 16 * 3, "display image");
    ips200_show_string(0, 16 * 4, "display points coordinate -->");
}

void function_b21(void) // set flag parameter
{
    ips200_show_string(0, 0, "set flag parameter -->");
    ips200_show_string(0, 16 * 1, "set speed");
    ips200_show_string(0, 16 * 2, "set pid");
    ips200_show_string(0, 16 * 3, "set course2 parameter");
    ips200_show_string(0, 16 * 4, "set course3 parameter");
    ips200_show_string(0, 16 * 5, "set distance");
}
void function_b22(void) // set speed
{
    ips200_show_string(0, 0, "set flag parameter");
    ips200_show_string(0, 16 * 1, "set speed -->");
    ips200_show_string(0, 16 * 2, "set pid");
    ips200_show_string(0, 16 * 3, "set course2 parameter");
    ips200_show_string(0, 16 * 4, "set course3 parameter");
    ips200_show_string(0, 16 * 5, "set distance");
}
void function_b23(void) // set pid
{
    ips200_show_string(0, 0, "set flag parameter");
    ips200_show_string(0, 16 * 1, "set speed");
    ips200_show_string(0, 16 * 2, "set pid -->");
    ips200_show_string(0, 16 * 3, "set course2 parameter");
    ips200_show_string(0, 16 * 4, "set course3 parameter");
    ips200_show_string(0, 16 * 5, "set distance");
}
void function_b24(void) // set course2 parameter
{
    ips200_show_string(0, 0, "set flag parameter");
    ips200_show_string(0, 16 * 1, "set speed");
    ips200_show_string(0, 16 * 2, "set pid");
    ips200_show_string(0, 16 * 3, "set course2 parameter -->");
    ips200_show_string(0, 16 * 4, "set course3 parameter");
    ips200_show_string(0, 16 * 5, "set distance");
}
void function_b25(void) // set course3 parameter
{
    ips200_show_string(0, 0, "set flag parameter");
    ips200_show_string(0, 16 * 1, "set speed");
    ips200_show_string(0, 16 * 2, "set pid");
    ips200_show_string(0, 16 * 3, "set course2 parameter");
    ips200_show_string(0, 16 * 4, "set course3 parameter -->");
    ips200_show_string(0, 16 * 5, "set distance");
}
void function_b26(void) // set distance
{
    ips200_show_string(0, 0, "set flag parameter");
    ips200_show_string(0, 16 * 1, "set speed");
    ips200_show_string(0, 16 * 2, "set pid");
    ips200_show_string(0, 16 * 3, "set course2 parameter");
    ips200_show_string(0, 16 * 4, "set course3 parameter");
    ips200_show_string(0, 16 * 5, "set distance -->");
}

void function_c21(void) // flash operation
{
    ips200_show_string(0, 16 * 0, "press key1 check page exist");
    ips200_show_string(0, 16 * 1, "press key2 clear all page");
    ips200_show_string(0, 16 * 2, "press key3 save flash");
    ips200_show_string(0, 16 * 3, "press key4 read flash");
}

/******************************************* *******************************************/
/*************************************** 第三部分 ***************************************/
/******************************************* *******************************************/
void function_a31(void) // collect points
{
    ips200_show_string(0, 0, "now latitude:");
    ips200_show_float(130, 0, gnss.latitude, 4, 6);
    ips200_show_string(0, 16 * 1, "now longitude:");
    ips200_show_float(130, 16 * 1, gnss.longitude, 4, 6);
    float distance_to_lastest_point;
    if (total_points_num > 0) // 采点过程中显示和最新采点的距离
    {
        ips200_show_string(0, 16 * 3, "latest latitude:");
        ips200_show_float(130, 16 * 3, temp_points[total_points_num - 1].lat, 3, 6);
        ips200_show_string(0, 16 * 4, "latest longitude:");
        ips200_show_float(130, 16 * 4, temp_points[total_points_num - 1].lon, 3, 6);

        distance_to_lastest_point = get_two_points_distance(gnss.latitude, gnss.longitude, temp_points[total_points_num - 1].lat, temp_points[total_points_num - 1].lon);
        ips200_show_string(0, 16 * 5, "latest distance:");
        ips200_show_float(130, 16 * 5, distance_to_lastest_point, 3, 2);
    }
    ips200_show_string(0, 16 * 6, "temp_points_num:");
    ips200_show_uint(150, 16 * 6, temp_point_num, 3);
    ips200_show_string(0, 16 * 7, "satellite_used:");
    ips200_show_int(130, 16 * 7, gnss.satellite_used, 2);
}
void function_a32(void) // display gps data
{
    ips200_show_string(0, 16 * 0, "now latitude:");
    ips200_show_float(130, 16 * 0, gnss.latitude, 4, 6);
    ips200_show_string(0, 16 * 1, "now longitude:");
    ips200_show_float(130, 16 * 1, gnss.longitude, 4, 6);
    ips200_show_string(0, 16 * 2, "next latitude:");
    ips200_show_float(130, 16 * 2, temp_points[next_point_order * 2].lat, 4, 6);
    ips200_show_string(0, 16 * 3, "next longitude:");
    ips200_show_float(130, 16 * 3, temp_points[next_point_order * 2].lon, 4, 6);

    ips200_show_string(0, 16 * 4, "total");
    ips200_show_uint(50, 16 * 4, temp_point_num, 2);
    ips200_show_string(70, 16 * 4, "next");
    ips200_show_uint(120, 16 * 4, next_point_order, 2);
    ips200_show_string(140, 16 * 4, "course");
    ips200_show_uint(200, 16 * 4, current_course, 1);

    ips200_show_string(0, 16 * 5, "azimuth");
    ips200_show_float(60, 16 * 5, azimuth, 3, 1);
    ips200_show_string(100, 16 * 5, "distance");
    ips200_show_float(180, 16 * 5, distance, 4, 1);

    ips200_show_string(0, 16 * 6, "steer");
    ips200_show_uint(60, 16 * 6, steer_duty, 4);
    ips200_show_string(120, 16 * 6, "motor");
    ips200_show_int(180, 16 * 6, final_motor_duty, 4);
    ips200_show_string(0, 16 * 7, "servo");
    ips200_show_uint(60, 16 * 7, servo_value, 4);
    ips200_show_string(120, 16 * 7, "motor");
    ips200_show_int(180, 16 * 7, motor_value, 4);

    ips200_show_string(0, 16 * 8, "degree error");
    ips200_show_float(130, 16 * 8, degree_error, 4, 6);
    ips200_show_string(0, 16 * 9, "departure distance");
    ips200_show_float(170, 16 * 9, departure_distance, 4, 2);
    ips200_show_string(0, 16 * 10, "departure azimuth");
    ips200_show_float(170, 16 * 10, departure_azimuth, 3, 2);

    ips200_show_string(0, 16 * 11, "traget");
    ips200_show_int(50, 16 * 11, target_speed, 3);
    ips200_show_string(90, 16 * 11, "real");
    ips200_show_int(130, 16 * 11, real_speed, 3);
    ips200_show_string(160, 16 * 11, "gnss");
    ips200_show_uint(200, 16 * 11, gnss.state, 1);

    ips200_show_string(0, 16 * 12, "yaw");
    ips200_show_float(30, 16 * 12, quat.yaw, 3, 1);
    ips200_show_string(70, 16 * 12, "pitch");
    ips200_show_float(120, 16 * 12, quat.pitch, 2, 1);
    ips200_show_string(160, 16 * 12, "roll");
    ips200_show_float(190, 16 * 12, quat.roll, 3, 1);

    ips200_show_string(0, 16 * 13, "start azimuth");
    ips200_show_float(170, 16 * 13, start_azimuth, 4, 2);

    ips200_show_int(0 * 8, 16 * 14, x6f_out[0], 3);
    ips200_show_int(8 * 8, 16 * 14, x6f_out[1], 3);
    ips200_show_int(16 * 8, 16 * 14, x6f_out[2], 3);
    ips200_show_int(0 * 8, 16 * 15, x6f_out[3], 3);
    ips200_show_int(8 * 8, 16 * 15, x6f_out[4], 3);
    ips200_show_int(16 * 8, 16 * 15, x6f_out[5], 3);

    ips200_show_string(0, 16 * 16, "remote");
    ips200_show_int(60, 16 * 16, flag_remote_control, 1);
    ips200_show_string(70, 16 * 16, "menu");
    ips200_show_int(150, 16 * 16, flag_menu_enable, 1);
    ips200_show_string(160, 16 * 16, "stop");
    ips200_show_int(220, 16 * 16, flag_car_stop, 1);
    ips200_show_string(0, 16 * 17, "calibrate");
    ips200_show_int(80, 16 * 17, yaw_calibrated, 1);
    ips200_show_string(90, 16 * 17, "gimbal");
    ips200_show_int(150, 16 * 17, flag_gimbal_departure, 1);
    ips200_show_string(160, 16 * 17, "stall");
    ips200_show_int(220, 16 * 17, flag_stall_protect, 1);

    ips200_show_string(0, 16 * 18, "total distance");
    ips200_show_float(140, 16 * 18, total_distance, 4, 1);
}
void function_a33(void) // display path
{
    user_gps_display_init(SCREEN_IPS200_SPI, 30, 30, 190, 270); // 240*320
#if PRESET_OR_NOT == 0
    user_gps_transition(points_order, total_points_num);
#elif PRESET_OR_NOT == 1
    user_gps_transition(preset_path, preset_point_num);
#endif
    user_gps_display(RGB565_WHITE);
    ips200_show_string(0, 16 * 0, "order");
    ips200_show_int(60, 16 * 0, point_need_adjust_order, 2); // 当前正在矫正的点的序号
    ips200_show_string(0, 16 * 16, "lat enable");
    ips200_show_uint(120, 16 * 16, flag_operate_lat, 1); // 矫正经度或纬度的标志位
#if PRESET_OR_NOT == 0
    ips200_show_float(0, 16 * 17, points_order[point_need_adjust_order].lat, 3, 6);
    ips200_show_float(130, 16 * 17, points_order[point_need_adjust_order].lon, 3, 6);
#elif PRESET_OR_NOT == 1
    ips200_show_float(0, 16 * 17, preset_path[point_need_adjust_order].lat, 3, 6);
    ips200_show_float(130, 16 * 17, preset_path[point_need_adjust_order].lon, 3, 6);
#endif
}
void function_a34(void) // display image & iamge data
{
    if (mt9v03x_finish_flag)
    {
        ips200_show_gray_image(0, 200, camera_image[0], MT9V03X_W, MT9V03X_H, MT9V03X_W, MT9V03X_H, fixed_threshold);
        mt9v03x_finish_flag = 0;
    }
// 以下镜头循迹的一些参数显示
#if 1
    ips200_show_string(0, 16 * 0, "parameter_index");
    ips200_show_uint(160, 16 * 0, parameter_index, 2);
    ips200_show_string(0, 16 * 1, "1 fixed thresholds");
    ips200_show_uint(160, 16 * 1, fixed_threshold, 3);
    ips200_show_string(0, 16 * 2, "2 mt9v03x p");
    ips200_show_float(160, 16 * 2, mt9v03x_steer_pid.kp, 3, 3);
    ips200_show_string(0, 16 * 3, "3 mt9v03x d");
    ips200_show_float(160, 16 * 3, mt9v03x_steer_pid.kd, 3, 3);
    ips200_show_string(0, 16 * 4, "4 search line");
    ips200_show_uint(160, 16 * 4, start_search_line, 3);
    ips200_show_string(0, 16 * 5, "5 target journey");
    // ips200_show_float(160, 16 * 5, target_mt9v03x_journey, 5, 1);
    // ips200_show_string(0, 16 * 8, "real journey");
    // ips200_show_int(160, 16 * 8, mt9v03x_journey, 5);
    ips200_show_string(0, 16 * 7, "total error");
    ips200_show_int(160, 16 * 7, total_error, 5);
    ips200_show_string(0, 16 * 8, "total white count");
    ips200_show_int(160, 16 * 8, total_white_pixel_count, 5);
    ips200_show_string(0, 16 * 9, "mt9v03x error");
    ips200_show_float(160, 16 * 9, mt9v03x_error, 4, 2);
    // ips200_show_string(0, 16 * 10, "start");
    // ips200_show_int(60, 16 * 10, white_start_row, 3);
    // ips200_show_string(90, 16 * 10, "end");
    // ips200_show_int(130, 16 * 10, white_end_row, 3);
#endif
}

void function_a35(void) // display collected path points coordinate
{
#if PRESET_OR_NOT == 0
    for (uint8 i = 0; i < total_points_num; i++)
    {
        ips200_show_float(0, 16 * i, points_order[i].lat, 3, 6);
        ips200_show_float(130, 16 * i, points_order[i].lon, 3, 6);
    }
#elif PRESET_OR_NOT == 1
    for (uint8 i = 0; i < preset_point_num; i++)
    {
        ips200_show_float(0, 16 * i, preset_path[i].lat, 3, 6);
        ips200_show_float(130, 16 * i, preset_path[i].lon, 3, 6);
    }
#endif
}

void function_b31(void) // set flag parameter
{
    ips200_show_string(0, 16 * 0, "parameter_index");
    ips200_show_uint(180, 16 * 0, parameter_index, 2);
    ips200_show_string(0, 16 * 1, "1 current course");
    ips200_show_int(180, 16 * 1, current_course, 1);
    ips200_show_string(0, 16 * 2, "2 car stop");
    ips200_show_int(180, 16 * 2, flag_car_stop, 1); // 比赛的时候需要把遥控器控制这俩标志位的代码注释掉
    ips200_show_string(0, 16 * 3, "3 remote control");
    ips200_show_int(180, 16 * 3, flag_remote_control, 1);
    ips200_show_string(0, 16 * 4, "4 gimbal departure");
    ips200_show_uint(180, 16 * 4, flag_gimbal_departure, 1);
    ips200_show_string(0, 16 * 5, "5 menu enable");
    ips200_show_int(180, 16 * 5, flag_menu_enable, 1);
}

void function_b32(void) // set speed
{
    ips200_show_string(0, 16 * 0, "parameter_index");
    ips200_show_uint(180, 16 * 0, parameter_index, 2);

    ips200_show_string(0, 16 * 1, "1 course1 far speed");
    ips200_show_int(180, 16 * 1, course1_far_point_spacing_speed, 3);
    ips200_show_string(0, 16 * 2, "2 course2 far speed");
    ips200_show_int(180, 16 * 2, course2_far_point_spacing_speed, 3);
    ips200_show_string(0, 16 * 3, "3 course3 far speed");
    ips200_show_int(180, 16 * 3, course3_far_point_spacing_speed, 3);
    ips200_show_string(0, 16 * 4, "4 veer speed");
    ips200_show_int(180, 16 * 4, veer_speed, 3);
    ips200_show_string(0, 16 * 5, "5 course2 start speed");
    ips200_show_int(180, 16 * 5, course2_start_speed, 3);
    ips200_show_string(0, 16 * 6, "6 cone speed");
    ips200_show_int(180, 16 * 6, cone_speed, 3);
    ips200_show_string(0, 16 * 7, "7 bridge speed");
    ips200_show_int(180, 16 * 7, bridge_speed, 3);
    ips200_show_string(0, 16 * 8, "8 bumpy speed");
    ips200_show_int(180, 16 * 8, bumpy_speed, 3);
    ips200_show_string(0, 16 * 9, "9 slope speed");
    ips200_show_int(180, 16 * 9, slope_speed, 3);
    ips200_show_string(0, 16 * 10, "10 element speed");
    ips200_show_int(180, 16 * 10, element_basic_speed, 3);
    ips200_show_string(0, 16 * 11, "11 far speed stride");
    ips200_show_int(180, 16 * 11, far_speed_stride, 3);
}
void function_b33(void) // set pid
{
    ips200_show_string(0, 16 * 0, "parameter_index");
    ips200_show_uint(180, 16 * 0, parameter_index, 2);

    ips200_show_string(0, 16 * 1, "1 speed p");
    ips200_show_float(160, 16 * 1, speed_pid.kp, 3, 3);
    ips200_show_string(0, 16 * 2, "2 speed i");
    ips200_show_float(160, 16 * 2, speed_pid.ki, 3, 3);
    ips200_show_string(0, 16 * 3, "3 speed d");
    ips200_show_float(160, 16 * 3, speed_pid.kd, 3, 3);

    ips200_show_string(0, 16 * 4, "4 azimuth p");
    ips200_show_float(160, 16 * 4, azimuth_yaw_steer_pid.kp, 3, 3);
    ips200_show_string(0, 16 * 5, "5 azimuth d");
    ips200_show_float(160, 16 * 5, azimuth_yaw_steer_pid.kd, 3, 3);

    ips200_show_string(0, 16 * 6, "6 imu p");
    ips200_show_float(160, 16 * 6, pure_imu_steer_pid.kp, 3, 3);
    ips200_show_string(0, 16 * 7, "7 imu d");
    ips200_show_float(160, 16 * 7, pure_imu_steer_pid.kd, 3, 3);
}

void function_b34(void) // set course2 parameter
{
    ips200_show_string(0, 16 * 0, "parameter_index");
    ips200_show_uint(180, 16 * 0, parameter_index, 2);

    ips200_show_string(0, 16 * 1, "1 cone number");
    ips200_show_int(180, 16 * 1, cone_number, 2);
}
void function_b35(void) // set course3 parameter
{
    ips200_show_string(0, 16 * 0, "parameter_index");
    ips200_show_uint(180, 16 * 0, parameter_index, 2);

    ips200_show_string(0, 16 * 1, "next point order");
    ips200_show_uint(180, 16 * 1, next_point_order, 2);
    ips200_show_string(0, 16 * 2, "1 bridge point order");
    ips200_show_int(180, 16 * 2, bridge_point_order, 2);
    ips200_show_string(0, 16 * 3, "2 bumpy point order");
    ips200_show_int(180, 16 * 3, bumpy_point_order, 2);
    ips200_show_string(0, 16 * 4, "3 lawn point order");
    ips200_show_int(180, 16 * 4, lawn_point_order, 2);
    ips200_show_string(0, 16 * 5, "4 slope point order");
    ips200_show_int(180, 16 * 5, slope_point_order, 2);
    ips200_show_string(0, 16 * 6, "5 first turn about");
    ips200_show_uint(180, 16 * 6, course3_first_turn_about_order, 3);
    ips200_show_string(0, 16 * 7, "6 second turn about");
    ips200_show_uint(180, 16 * 7, course3_second_turn_about_order, 3);
}
void function_b36(void) // set distance
{
    ips200_show_string(0, 16 * 0, "parameter_index");
    ips200_show_uint(180, 16 * 0, parameter_index, 2);

    ips200_show_string(0, 16 * 1, "change point distance");
    ips200_show_string(0, 16 * 2, "1 turn about");
    ips200_show_float(180, 16 * 2, change_point_distance, 2, 2);
    ips200_show_string(0, 16 * 3, "2 cone");
    ips200_show_float(180, 16 * 3, cone_change_point_distance, 2, 2);
    ips200_show_string(0, 16 * 4, "3 course3 element");
    ips200_show_float(180, 16 * 4, element_change_point_distance, 2, 2);

    ips200_show_string(0, 16 * 5, "range distance");
    ips200_show_string(0, 16 * 6, "4 course1");
    ips200_show_float(180, 16 * 6, course1_point_range_distance, 2, 2);
    ips200_show_string(0, 16 * 7, "5 course23");
    ips200_show_float(180, 16 * 7, course23_point_range_distance, 2, 2);
    ips200_show_string(0, 16 * 8, "6 element");
    ips200_show_float(180, 16 * 8, element_range_distance, 2, 2);
}

/******************************************* *******************************************/
/************************************** 菜单核心函数 **************************************/
/******************************************* *******************************************/
uint8 flag_key1 = 0, flag_key2 = 0, flag_key3 = 0, flag_key4 = 0;
void menu_control(void)
{
    const menu_node *current = &menu_nodes[current_index];

    if (!gpio_get_level(SWITCH2)) // 右拨码开关在上表示按键切换菜单
    {
        if (flag_key1)
        {
            ips200_clear();
            flag_key1 = 0;
            current_index = current->parent;
        }
        if (flag_key2)
        {
            ips200_clear();
            flag_key2 = 0;
            current_index = current->first_child;
        }
        if (flag_key3)
        {
            ips200_clear();
            flag_key3 = 0;
            current_index = current->prev;
        }
        if (flag_key4)
        {
            ips200_clear();
            flag_key4 = 0;
            current_index = current->next;
        }
    }
    menu_nodes[current_index].display();
}
