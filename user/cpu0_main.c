
#include "zf_common_headfile.h"
#include "ctrv_ekf.h"
#pragma section all "cpu0_dsram"
// 优化：堵转逻辑
// 核1 遥控 按键 菜单
int core0_main(void)
{
    clock_init();
    debug_init();

    car_init();

    pit_ms_init(CCU60_CH0, 5);  // 方向环
//    pit_ms_init(CCU60_CH1, 20); // 编码器→科三过元素时路程积分+万向发车路程积分+速度闭环
//    pit_ms_init(CCU61_CH0, 1);  // 四元数
//    pit_ms_init(CCU60_CH1, 5); // 空
    pit_ms_init(CCU61_CH0, 5);  // 四元数、编码器（科三过元素时路程积分+万向发车路程积分+速度闭环）、CTRV-EKF 预测和更新
#if REMOTE_CONTROL
    pit_us_init(CCU61_CH1, 10); // 遥控
#endif

    cpu_wait_event_ready();
    while (1)
    {
        if (gnss_flag)
        {
            gnss_flag = 0;
            if (0 == gnss_data_parse())
            {
                ctrv_ekf_notify_gnss();
            }
        }

#if REMOTE_CONTROL
        remote_control();
#endif
        key_status();
        key_operation();
        menu_control(); // 菜单核心函数

#if ZF_OSCILLOSCOPE
        seekfree_assistant_oscilloscope_send(&oscilloscope_data);
        oscilloscope_data.data[0] = (float)final_motor_duty;
#endif

        // 测试输出
        //  quaternion *angles = get_euler_angles(); // &quat 通过函数接口访问数据,获取姿态数据（只读访问）
        //  printf("Roll:%.2f° Pitch:%.2f° Yaw:%.2f°\r\n",
        //         angles->roll, angles->pitch, angles->yaw);
        //  system_delay_ms(100);
        // printf("%d\n", current_index);
    }
}

#pragma section all restore
