#ifndef _CTRV_EKF_H_
#define _CTRV_EKF_H_

#include "zf_common_headfile.h"

#define CTRV_EKF_DT_S                         0.005f
#define CTRV_WHEEL_DIAMETER_M                 0.072f
#define CTRV_WHEEL_COUNTS_PER_REVOLUTION      2600.0f
#define CTRV_ENCODER_MPS_PER_COUNT            ((3.14159265358979323846f * CTRV_WHEEL_DIAMETER_M) / \
                                               (CTRV_WHEEL_COUNTS_PER_REVOLUTION * CTRV_EKF_DT_S))

#define CTRV_GNSS_ORIGIN_SAMPLE_COUNT         10U
#define CTRV_GNSS_ORIGIN_MAX_STEP_M           2.0f
#define CTRV_GNSS_NIS_GATE                    9.21f

#define CTRV_PROCESS_ACCEL_STD_MPS2           1.0f
#define CTRV_PROCESS_YAW_ACCEL_STD_RAD_S2     2.0f

#define CTRV_GNSS_POSITION_STD_M              1.50f
#define CTRV_ENCODER_SPEED_STD_MPS            0.12f
#define CTRV_IMU_YAW_STD_RAD                  (3.0f * DEG_TO_RAD)
#define CTRV_GYRO_STD_RAD_S                   (5.0f * DEG_TO_RAD)

typedef struct
{
    float x;
    float y;
    float speed;
    float yaw;
    float yaw_rate;
} ctrv_ekf_state_t;

extern volatile uint8 ctrv_ekf_initialized;
extern volatile uint8 ctrv_ekf_position_valid;
extern volatile double ctrv_ekf_latitude;
extern volatile double ctrv_ekf_longitude;
extern volatile ctrv_ekf_state_t ctrv_ekf_output;

void ctrv_ekf_reset(void);
void ctrv_ekf_notify_gnss(void);
void ctrv_ekf_timer_update(void);

double ctrv_ekf_get_latitude(void);
double ctrv_ekf_get_longitude(void);

#endif
