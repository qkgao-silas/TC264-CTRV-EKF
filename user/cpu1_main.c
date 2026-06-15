
#include "zf_common_headfile.h"
#pragma section all "cpu1_dsram"

// 核2 切点逻辑 三个科目的循迹逻辑
void core1_main(void)
{
    disable_Watchdog();
    interrupt_global_enable(0);

    cpu_wait_event_ready();
    while (1)
    {
        car_departure();

        if (gnss.state)
        {
            change_point();
        }
#if COURSE3_MODE == 1
        if (current_course == 3)
        {
            image_process();
        }
#endif
        all_course_speed_control();
    }
}

// 镜头原图像 宽、高 : MT9V03X_W(188)  MT9V03X_H(120)
// ips200 宽、高 : ips200_width_max = 240  ips200_height_max = 320
#pragma section all restore
