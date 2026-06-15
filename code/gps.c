

#include "zf_common_headfile.h"

/***************************************************************************************
****************************************************************************************
*****                                                                              *****
*****                          坐标系转换以及显示 函数群                            *****
*****                                                                              *****
****************************************************************************************
****************************************************************************************/
static int16 display_start_x = 0;
static int16 display_start_y = 0;
static int16 display_width = 0;
static int16 display_high = 0;
static int16 transition_point_num = 0;
static plane_point plane_point_data[DISPLAY_POINT_MAX];
static screen_point screen_point_data[DISPLAY_POINT_MAX];
static screen_type_enum display_screen_type = SCREEN_IPS114;
//-----------------------------------------------------------
// 函数简介  经纬度 球面坐标系   转换为 平面坐标系   单位为米
// 参数说明  gps_point_input 经纬度数据
// 返回參数  void
// 使用示例
//-----------------------------------------------------

static void spherical_to_plane(gps_point *gps_point_input)
{
    double meters_per_degree_lat = 0;

    double meters_per_degree_lon = 0;

    if (transition_point_num > 1)
    {
        meters_per_degree_lat = (PI / 180) * MY_EARTH_RADIUS;

        meters_per_degree_lon = meters_per_degree_lat * cos(gps_point_input[0].lat * PI / 180);

        for (int i = 0; i < transition_point_num; i++)
        {
            plane_point_data[i].x = (gps_point_input[i].lon - gps_point_input[0].lon) * meters_per_degree_lon;
            plane_point_data[i].y = (gps_point_input[i].lat - gps_point_input[0].lat) * meters_per_degree_lat;
        }
    }
}

//----------------------------------------------
// 函数简介    平面坐标系转换为屏幕坐标
// 返回參数    void
// 使用示例    plane_to_screen();
// 备注信息
//-----------------------------------------------
static void plane_to_screen(void)
{
    double min_x = plane_point_data[0].x;
    double max_x = plane_point_data[0].x;
    double min_y = plane_point_data[0].y;
    double max_y = plane_point_data[0].y;

    double width = 0.0f;
    double height = 0.0f;
    double scale_x = 0.0f;
    double scale_y = 0.0f;
    double scale = 0.0f;
    double x_offset = 0.0;
    double y_offset = 0.0;

    if (transition_point_num > 1)
    {
        for (int i = 1; i < transition_point_num; i++) // 找出坐标范围
        {
            min_x = fmin(min_x, plane_point_data[i].x);
            max_x = fmax(max_x, plane_point_data[i].x);
            min_y = fmin(min_y, plane_point_data[i].y);
            max_y = fmax(max_y, plane_point_data[i].y);
        }
        if (max_x - min_x > EPSILON && max_y - min_y > EPSILON) // 所有点位没有重合则进行下一步计算
        {
            // 计算缩放比例
            width = max_x - min_x; // 坐标范围宽度

            height = max_y - min_y; // 坐标范围 高度

            scale_x = (double)display_width / width; // 计算宽度缩放比例

            scale_y = (double)display_high / height; // 计算高度缩放比例

            scale = fmin(scale_x, scale_y); // 以更小的缩放比作为最终缩放比

            if (scale == scale_x) // 宽度填满，高度居中
            {
                y_offset = ((double)display_high - height * scale) / 2.0;
            }
            else // 高度填满，宽度居中
            {
                x_offset = ((double)display_width - width * scale) / 2.0;
            }
            for (int i = 0; i < transition_point_num; i++) // 最终坐标转换
            {
                screen_point_data[i].x = (plane_point_data[i].x - min_x) * scale + x_offset;
                //  北方向对应屏幕上方（反转Y轴）
                //  平面坐标系：y 越大表示越北
                //   屏幕坐标系：y越大表示越南
                screen_point_data[i].y = (double)display_high - ((plane_point_data[i].y - min_y) * scale + y_offset);
            }
        }
    }
}

//---------------------------------------------------------
// 函数简介    GPS坐标系转换为屏幕显示位置
// 參数说明    gps_point_input经纬度数据
// 參数说明    point_num   数据长度
// 返回參数    void
// 使用示例    user_gps_transition(gps_point_test, sizeof(gps_point_test) / sizeof(gps_point_test[0]));
// 备注信息
//------------------------------------------------------------------
void user_gps_transition(gps_point *gps_point_input, int16 point_num)
{
    zf_assert(point_num < DISPLAY_POINT_MAX); // 需要显示的点的数量超过了最大显示数量需要自行修改DISPLAY_POINT_MAX的值

    transition_point_num = point_num;

    memset(plane_point_data, 0, sizeof(plane_point_data)); // 清除之前的平面坐标系数据

    memset(screen_point_data, 0, sizeof(screen_point_data)); // 清除之前的屏幕坐标数据

    spherical_to_plane(gps_point_input); // 经纬度球面坐标系转换为平面坐标系

    plane_to_screen(); // 平面坐标系转换为屏幕显示点位
}

//---------------------------------------------------------
// 函数简介    GPS坐标系屏幕显示
// 參数说明    display_color   线条颜色
// 返回參数    void
// 使用示例    user_gps_display();
// 备注信息
//------------------------------------------------------------------
void user_gps_display(uint16 display_color)
{
    for (int i = 0; i < (transition_point_num - 1); i++)
    {
        switch (display_screen_type)
        {
        case SCREEN_IPS114:
        {
            ips114_draw_line((uint16)screen_point_data[i].x + display_start_x,
                             (uint16)screen_point_data[i].y + display_start_y,
                             (uint16)screen_point_data[i + 1].x + display_start_x,
                             (uint16)screen_point_data[i + 1].y + display_start_y,
                             display_color);
        }
        break;
        case SCREEN_IPS200_SPI:
        case SCREEN_IPS200_PARALLEL8:
        {
            ips200_draw_line((uint16)screen_point_data[i].x + display_start_x,
                             (uint16)screen_point_data[i].y + display_start_y,
                             (uint16)screen_point_data[i + 1].x + display_start_x,
                             (uint16)screen_point_data[i + 1].y + display_start_y,
                             display_color);
            // printf("%d\t", ((uint16)screen_point_data[0].x + display_start_x));
            // printf("%d\n", ((uint16)screen_point_data[0].y + display_start_y));
        }
        break;
        case SCREEN_TFT180:
        {
            tft180_draw_line((uint16)screen_point_data[i].x + display_start_x,
                             (uint16)screen_point_data[i].y + display_start_y,
                             (uint16)screen_point_data[i + 1].x + display_start_x,
                             (uint16)screen_point_data[i + 1].y + display_start_y,
                             display_color);
        }
        break;
        }
    }
}

//---------------------------------------
// 函数简介      GPS坐标显示初始化
// 參数说明      screen_type 屏幕类型参考screen_type_enum枚举
// 參数说明      start_x     显示的范围起点 x
// 參数说明      start y     显示的范围起点 y
// 參数说明      width       显示的宽度
// 參数说明      high        显示的高度
// 返回參数      void
// 使用示例      user_gps_display_init(SCREEN_IPS200_SPI, 10, 10, 220, 300);
// 备注信息
//----------------------------------------
void user_gps_display_init(screen_type_enum screen_type, int16 start_x, int16 start_y, int16 width, int16 high)
{
    display_start_x = start_x;
    display_start_y = start_y;
    display_width = width - 1;
    display_high = high - 1;
    display_screen_type = screen_type;
}
#if PRESET_OR_NOT

#if PRESET_COURSE == 1
// 科一 预留点位
gps_point preset_path[] =
    {
        // {30.319585, 120.335133}, // 固定发车点
        // {30.318953, 120.335143},
        // {30.319592, 120.335150},

        {30.319646, 120.335116}, // 固定发车点
        {30.318994, 120.335111},
        {30.319657, 120.335123},
        // {30.319374, 120.335975}, // 固定发车点
        // {30.318965, 120.335996},
        // {30.319380, 120.336064},
};

#elif PRESET_COURSE == 2
// 科二 预留点位
gps_point preset_path[] =
    {
        {30.319510, 120.336070}, // 固定发车点

        {30.319309, 120.335994}, // 右1
        {30.319254, 120.336031}, // 左1
        {30.319219, 120.335986}, // 右2
        {30.319198, 120.336025}, // 左2
        {30.319150, 120.335993}, // 右3

        {30.319005, 120.335995}, // 调头

        {30.319150, 120.336030}, // 左1
        {30.319198, 120.335980}, // 右1
        {30.319219, 120.336031}, // 左2
        {30.319254, 120.335980}, // 右2
        {30.319309, 120.336031}, // 左3

        {30.319380, 120.336031}, // 终点

        // {30.319358, 120.336002}, // 固定发车点

        // {30.319309, 120.335994}, // 右1
        // {30.319254, 120.336031}, // 左1
        // {30.319219, 120.335986}, // 右2
        // {30.319198, 120.336025}, // 左2
        // {30.319150, 120.335993}, // 右3

        // {30.319005, 120.335995}, // 调头

        // {30.319118, 120.336030}, // 左1
        // {30.319156, 120.335980}, // 右1
        // {30.319165, 120.336031}, // 左2
        // {30.319213, 120.335980}, // 右2
        // {30.319260, 120.336016}, // 左3

        // {30.319380, 120.336019}, // 终点
};

#elif PRESET_COURSE == 3
// 科三 预留点位
gps_point preset_path[] =
    {
        {30.319363, 120.335963}, // 固定发车点
        {30.319444, 120.336005},
        {30.319497, 120.336005},
        {30.319561, 120.336015},
        {30.319638, 120.336015},

        {30.319740, 120.336033},

        {30.319667, 120.336043},
        {30.319544, 120.336038},
        {30.319467, 120.336025},
        {30.319386, 120.336045},

        // {30.319390, 120.336032},
        // {30.319439, 120.336034},
        // {30.319492, 120.336034},
        // {30.319556, 120.336038},
        // {30.319633, 120.336048},

        // {30.319735, 120.336045},

        // {30.319662, 120.336049},
        // {30.319539, 120.336051},
        // {30.319462, 120.336058},
        // {30.319381, 120.336056},
};
#endif

#endif