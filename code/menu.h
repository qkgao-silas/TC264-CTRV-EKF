
#ifndef CODE_MENU_H_
#define CODE_MENU_H_

#include "zf_common_headfile.h"

typedef enum
{
    MENU_LAYER_ROOT, // 根层
    MENU_LAYER_1,    // 第一层
    MENU_LAYER_2,    // 第二层
    MENU_LAYER_3     // 第三层
} menu_layer;

typedef struct
{
    menu_layer layer;      // 所属层级
    int8_t parent;         // 父节点索引（-1表示无父节点） back
    int8_t prev;           // 同层前一个节点索引 up
    int8_t next;           // 同层后一个节点索引 down
    int8_t first_child;    // 第一个子节点索引（-1表示无子节点） enter
    void (*display)(void); // 显示函数
} menu_node;

typedef enum
{
    INDEX_ROOT, // 根节点（必须为0）

    INDEX_A1,
    INDEX_B1,
    INDEX_C1, // 第一层

    INDEX_A21,
    INDEX_A22,
    INDEX_A23,
    INDEX_A24,
    INDEX_A25, // 第二层 - A分支

    INDEX_B21,
    INDEX_B22,
    INDEX_B23,
    INDEX_B24,
    INDEX_B25,
    INDEX_B26, // 第二层 - B分支

    INDEX_C21, // 第二层 - C分支

    INDEX_A31,
    INDEX_A32,
    INDEX_A33,
    INDEX_A34,
    INDEX_A35, // 第三层 - A分支

    INDEX_B31,
    INDEX_B32,
    INDEX_B33,
    INDEX_B34,
    INDEX_B35,
    INDEX_B36, // 第三层 - B分支

    MENU_NODE_COUNT // 自动计算总数
} menu_index;

extern menu_index current_index;

void display_root(void);
// current,up,down,back,enter 第一层
void function_a1(void); // car control --> gps + camera
void function_b1(void); // regulate parameter
void function_c1(void); // flash_operation

// current,up,down,back,enter 第二层
void function_a21(void); // collect points
void function_a22(void); // display gps data
void function_a23(void); // display path & regulate path point
void function_a24(void); // display image & image data
void function_a25(void); // display collected path points coordinate

void function_b21(void); // set flag parameter
void function_b22(void); // set speed
void function_b23(void); // set pid
void function_b24(void); // set course2 parameter
void function_b25(void); // set course3 parameter
void function_b26(void); // set distance

void function_c21(void); // flash operation

// current,up,down,back,enter 第三层
void function_a31(void); // collect points
void function_a32(void); // display gps data
void function_a33(void); // display path & regulate path point
void function_a34(void); // display image & image data
void function_a35(void); // display collected path points coordinate

void function_b31(void); // set flag parameter
void function_b32(void); // set speed
void function_b33(void); // set pid
void function_b34(void); // set course2 parameter
void function_b35(void); // set course3 parameter
void function_b36(void); // set distance

void menu_control(void);

#endif

#if 0 // 旧菜单
void adjusted_points_display() // 显示矫正后的路径的坐标
{
    for (int i = 0; i < total_points_num; i++)
    {
        ips200_show_float(0, 16 * i, points_order[i].lat, 4, 6);
        ips200_show_float(100, 16 * i, points_order[i].lon, 4, 6);
    }
}


void display_root(void);
// current,up,down,back,enter 第一层
void function_a1(void); // car control --> gps + camera
void function_b1(void); // regulate parameter
void function_c1(void); // flash_operation

// current,up,down,back,enter 第
void function_a21(void); // collect points
void function_a22(void); // display gps data
void function_a23(void); // display path & regulate path point
void function_a24(void); // display image & image data

void function_b21(void); // set 4 direction_loop pd
void function_b22(void); // set 6 motor duty
void function_b23(void); // set 5 course2 parameter
void function_b24(void); // set 3 course3 parameter
void function_b25(void); // set flag parameter

void function_c21(void); // set far_point_spacing_duty
void function_c22(void); // set veer_duty
void function_c23(void); // set bridge_duty
void function_c24(void); // set bumpy_duty
void function_c25(void); // set change_point_distance
void function_c26(void); // set point_range_distance
void function_c27(void); // none

void function_d21(void); // chose course
void function_d22(void); // course2 set cone num
void function_d23(void); // course3 set bridge point order
void function_d24(void); // course3 set bumpy point order
void function_d25(void); // course3 set slope point order
void function_d26(void); // course3 display 3element satrt & finish flag

// current,up,down,back,enter 第三层
void function_a31(void); // collect points
void function_a32(void); // display gps data
void function_a33(void); // display path & regulate path point
void function_a34(void); // display image & image data

void function_b31(void); // set imu direction_loop p
void function_b32(void); // set imu direction_loop d
void function_b33(void); // set gps_direction direction_loop p
void function_b34(void); // set gps_direction direction_loop d
void function_b35(void); // set mt9v03x direction_loop p
void function_b36(void); // set mt9v03x direction_loop d
void function_b37(void); // set inertial_navigation direction_loop p
void function_b38(void); // set inertial_navigation direction_loop d

void function_c31(void); // set far_point_spacing_duty
void function_c32(void); // set veer_duty
void function_c33(void); // set bridge_duty
void function_c34(void); // set bumpy_duty
void function_c35(void); // set change_point_distance
void function_c36(void); // set point_range_distance
void function_c37(void); // none

void function_d31(void); // chose course
void function_d32(void); // course2 set cone num
void function_d33(void); // course3 set bridge point order
void function_d34(void); // course3 set bumpy point order
void function_d35(void); // course3 set slope point order
void function_d36(void); // course3 display 3element satrt & finish flag


menu_table table[54] = // 240 * 320
    {
        // current,up,down,back,enter 第一层
        {0, 3, 1, 0, 4, function_a1},
        {1, 0, 2, 1, 8, function_b1},
        {2, 1, 3, 2, 16, function_c1},
        {3, 2, 0, 3, 23, function_d1},

        // current,up,down,back,enter 第二层
        {4, 7, 5, 0, 29, function_a21},
        {5, 4, 6, 0, 30, function_a22},
        {6, 5, 7, 0, 31, function_a23},
        {7, 6, 4, 0, 32, function_a24},

        {8, 15, 9, 1, 33, function_b21},
        {9, 8, 10, 1, 34, function_b22},
        {10, 9, 11, 1, 35, function_b23},
        {11, 10, 12, 1, 36, function_b24},
        {12, 11, 13, 1, 37, function_b25},
        {13, 12, 14, 1, 38, function_b26},
        {14, 13, 15, 1, 39, function_b27},
        {15, 14, 8, 1, 40, function_b28},

        {16, 22, 17, 2, 41, function_c21},
        {17, 16, 18, 2, 42, function_c22},
        {18, 17, 19, 2, 43, function_c23},
        {19, 18, 20, 2, 44, function_c24},
        {20, 19, 21, 2, 45, function_c25},
        {21, 20, 22, 2, 46, function_c26},
        {22, 21, 16, 2, 47, function_c27},

        {23, 28, 24, 3, 48, function_d21},
        {24, 23, 25, 3, 49, function_d22},
        {25, 24, 26, 3, 50, function_d23},
        {26, 25, 27, 3, 51, function_d24},
        {27, 26, 28, 3, 52, function_d25},
        {28, 27, 23, 3, 53, function_d26},

        // current,up,down,back,enter 第三层
        {29, 29, 29, 4, 29, function_a31},
        {30, 30, 30, 5, 30, function_a32},
        {31, 31, 31, 6, 31, function_a33},
        {32, 32, 32, 7, 32, function_a34},

        {33, 33, 33, 8, 33, function_b31},
        {34, 34, 34, 9, 34, function_b32},
        {35, 35, 35, 10, 35, function_b33},
        {36, 36, 36, 11, 36, function_b34},
        {37, 37, 37, 12, 37, function_b35},
        {38, 38, 38, 13, 38, function_b36},
        {39, 39, 39, 14, 39, function_b37},
        {40, 40, 40, 15, 40, function_b38},

        {41, 41, 41, 16, 41, function_c31},
        {42, 42, 42, 17, 42, function_c32},
        {43, 43, 43, 18, 43, function_c33},
        {44, 44, 44, 19, 44, function_c34},
        {45, 45, 45, 20, 45, function_c35},
        {46, 46, 46, 21, 46, function_c36},
        {47, 47, 47, 22, 47, function_c37},

        {48, 48, 48, 23, 48, function_d31},
        {49, 49, 49, 24, 49, function_d32},
        {50, 50, 50, 25, 50, function_d33},
        {51, 51, 51, 26, 51, function_d34},
        {52, 52, 52, 27, 52, function_d35},
        {53, 53, 53, 28, 53, function_d36},
};

typedef struct
{
    char current;                    // 显示层数
    char up;                         // 上翻
    char down;                       // 下翻
    char back;                       // 返回
    char enter;                      // 确认
    void (*current_operation)(void); // 显示函数
} menu_table;
#endif
