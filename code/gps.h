#ifndef _CODE_gps_H_
#define _CODE_gps_H_

#include "zf_common_headfile.h"

#define MY_EARTH_RADIUS 6371000.0 // 地球半径，单位：米 6378137
#define EPSILON 1e-9              // 浮点最小误差
#define DISPLAY_POINT_MAX 100     // 最大点位，可自行调整

typedef struct
{
    double lat; // 纬度
    double lon; // 经度
} gps_point;

typedef struct
{
    double x; // 东方向坐标（单位：米，相对于第一个点）
    double y; // 北方向坐标（单位：米，相对于第一个点）
} plane_point;

typedef struct
{
    double x; // 屏幕X坐标
    double y; // 屏幕Y坐标
} screen_point;

typedef enum
{
    SCREEN_IPS114,
    SCREEN_IPS200_SPI,
    SCREEN_IPS200_PARALLEL8,
    SCREEN_TFT180,
} screen_type_enum;

extern gps_point points_order[30];
extern gps_point temp_points[30];
extern gps_point preset_path[];

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                          坐标系转换以及显示 函数群                            *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/

void user_gps_transition(gps_point *gps_point_input, int16 poitn_num);
void user_gps_display(uint16 color);
void user_gps_display_init(screen_type_enum screen_type, int16 start_x, int16 start_y, int16 width, int16 high);

#endif
