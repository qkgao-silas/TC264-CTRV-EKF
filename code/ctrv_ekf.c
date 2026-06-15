#include "ctrv_ekf.h"

#define CTRV_STATE_DIM 5
#define CTRV_EARTH_RADIUS_M 6371000.0
#define CTRV_PI_F 3.14159265358979323846f
#define CTRV_TWO_PI_F (2.0f * CTRV_PI_F)
#define CTRV_YAW_RATE_EPS 1.0e-3f

enum
{
    CTRV_X = 0,
    CTRV_Y,
    CTRV_V,
    CTRV_YAW,
    CTRV_YAW_RATE
};

static float state[CTRV_STATE_DIM];
static float covariance[CTRV_STATE_DIM][CTRV_STATE_DIM];

static double origin_latitude;
static double origin_longitude;
static double meters_per_degree_latitude;
static double meters_per_degree_longitude;

static volatile uint8 gnss_update_pending;
static volatile double pending_latitude;
static volatile double pending_longitude;
static volatile uint8 pending_gnss_state;

static uint8 origin_sample_count;
static double origin_latitude_sum;
static double origin_longitude_sum;
static double last_origin_sample_latitude;
static double last_origin_sample_longitude;
static uint8 last_origin_sample_valid;

volatile uint8 ctrv_ekf_initialized = 0;
volatile uint8 ctrv_ekf_position_valid = 0;
volatile double ctrv_ekf_latitude = 0.0;
volatile double ctrv_ekf_longitude = 0.0;
volatile ctrv_ekf_state_t ctrv_ekf_output = {0};


static float gnss_distance_m(double latitude1, double longitude1,
                             double latitude2, double longitude2)
{
    double mean_latitude_rad = 0.5 * (latitude1 + latitude2) * 3.14159265358979323846 / 180.0;
    double delta_latitude_rad = (latitude2 - latitude1) * 3.14159265358979323846 / 180.0;
    double delta_longitude_rad = (longitude2 - longitude1) * 3.14159265358979323846 / 180.0;
    double north_m = CTRV_EARTH_RADIUS_M * delta_latitude_rad;
    double east_m = CTRV_EARTH_RADIUS_M * cos(mean_latitude_rad) * delta_longitude_rad;

    return (float)sqrt(north_m * north_m + east_m * east_m);
}

static void reset_origin_collection(void)
{
    origin_sample_count = 0;
    origin_latitude_sum = 0.0;
    origin_longitude_sum = 0.0;
    last_origin_sample_valid = 0;
}

static uint8 collect_origin_sample(double latitude, double longitude,
                                   double *average_latitude,
                                   double *average_longitude)
{
    if (last_origin_sample_valid &&
        gnss_distance_m(last_origin_sample_latitude, last_origin_sample_longitude,
                        latitude, longitude) > CTRV_GNSS_ORIGIN_MAX_STEP_M)
    {
        reset_origin_collection();
    }

    origin_latitude_sum += latitude;
    origin_longitude_sum += longitude;
    origin_sample_count++;
    last_origin_sample_latitude = latitude;
    last_origin_sample_longitude = longitude;
    last_origin_sample_valid = 1;

    if (origin_sample_count < CTRV_GNSS_ORIGIN_SAMPLE_COUNT)
    {
        return 0;
    }

    *average_latitude = origin_latitude_sum / (double)origin_sample_count;
    *average_longitude = origin_longitude_sum / (double)origin_sample_count;
    reset_origin_collection();
    return 1;
}

static float normalize_angle(float angle)
{
    while (angle > CTRV_PI_F)
    {
        angle -= CTRV_TWO_PI_F;
    }
    while (angle < -CTRV_PI_F)
    {
        angle += CTRV_TWO_PI_F;
    }
    return angle;
}

static void local_to_gnss(float x, float y, double *latitude, double *longitude)
{
    *latitude = origin_latitude + (double)y / meters_per_degree_latitude;
    *longitude = origin_longitude + (double)x / meters_per_degree_longitude;
}

static void gnss_to_local(double latitude, double longitude, float *x, float *y)
{
    *x = (float)((longitude - origin_longitude) * meters_per_degree_longitude);
    *y = (float)((latitude - origin_latitude) * meters_per_degree_latitude);
}

static void publish_output(void)
{
    double latitude;
    double longitude;

    local_to_gnss(state[CTRV_X], state[CTRV_Y], &latitude, &longitude);

    ctrv_ekf_output.x = state[CTRV_X];
    ctrv_ekf_output.y = state[CTRV_Y];
    ctrv_ekf_output.speed = state[CTRV_V];
    ctrv_ekf_output.yaw = state[CTRV_YAW];
    ctrv_ekf_output.yaw_rate = state[CTRV_YAW_RATE];

    ctrv_ekf_latitude = latitude;
    ctrv_ekf_longitude = longitude;
    ctrv_ekf_position_valid = 1;
}

static void initialize_filter(double latitude, double longitude,
                              float speed, float yaw, float yaw_rate)
{
    uint8 i;
    uint8 j;

    origin_latitude = latitude;
    origin_longitude = longitude;
    meters_per_degree_latitude = (CTRV_EARTH_RADIUS_M * 3.14159265358979323846) / 180.0;
    meters_per_degree_longitude = meters_per_degree_latitude * cos(origin_latitude * 3.14159265358979323846 / 180.0);

    state[CTRV_X] = 0.0f;
    state[CTRV_Y] = 0.0f;
    state[CTRV_V] = speed;
    state[CTRV_YAW] = normalize_angle(yaw);
    state[CTRV_YAW_RATE] = yaw_rate;

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        for (j = 0; j < CTRV_STATE_DIM; j++)
        {
            covariance[i][j] = 0.0f;
        }
    }

    covariance[CTRV_X][CTRV_X] = 2.25f;
    covariance[CTRV_Y][CTRV_Y] = 2.25f;
    covariance[CTRV_V][CTRV_V] = 0.25f;
    covariance[CTRV_YAW][CTRV_YAW] = 0.04f;
    covariance[CTRV_YAW_RATE][CTRV_YAW_RATE] = 0.09f;

    ctrv_ekf_initialized = 1;
    publish_output();
}

void ctrv_ekf_reset(void)
{
    ctrv_ekf_initialized = 0;
    ctrv_ekf_position_valid = 0;
    gnss_update_pending = 0;
    reset_origin_collection();
}

void ctrv_ekf_notify_gnss(void)
{
    pending_latitude = gnss.latitude;
    pending_longitude = gnss.longitude;
    pending_gnss_state = gnss.state;
    gnss_update_pending = 1;
}

static void predict(float dt)
{
    float transition[CTRV_STATE_DIM][CTRV_STATE_DIM] = {{0}};
    float temp[CTRV_STATE_DIM][CTRV_STATE_DIM] = {{0}};
    float new_covariance[CTRV_STATE_DIM][CTRV_STATE_DIM] = {{0}};
    float yaw = state[CTRV_YAW];
    float yaw_rate = state[CTRV_YAW_RATE];
    float speed = state[CTRV_V];
    float yaw_next = yaw + yaw_rate * dt;
    uint8 i;
    uint8 j;
    uint8 k;

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        transition[i][i] = 1.0f;
    }

    if (fabsf(yaw_rate) > CTRV_YAW_RATE_EPS)
    {
        float sin_yaw = sinf(yaw);
        float cos_yaw = cosf(yaw);
        float sin_yaw_next = sinf(yaw_next);
        float cos_yaw_next = cosf(yaw_next);
        float inv_rate = 1.0f / yaw_rate;
        float inv_rate_sq = inv_rate * inv_rate;
        float dx_term = cos_yaw - cos_yaw_next;
        float dy_term = sin_yaw_next - sin_yaw;

        state[CTRV_X] += speed * inv_rate * dx_term;
        state[CTRV_Y] += speed * inv_rate * dy_term;

        transition[CTRV_X][CTRV_V] = inv_rate * dx_term;
        transition[CTRV_X][CTRV_YAW] = speed * inv_rate * (sin_yaw_next - sin_yaw);
        transition[CTRV_X][CTRV_YAW_RATE] = speed * ((yaw_rate * dt * sin_yaw_next) - dx_term) * inv_rate_sq;

        transition[CTRV_Y][CTRV_V] = inv_rate * dy_term;
        transition[CTRV_Y][CTRV_YAW] = speed * inv_rate * (cos_yaw_next - cos_yaw);
        transition[CTRV_Y][CTRV_YAW_RATE] = speed * ((yaw_rate * dt * cos_yaw_next) - dy_term) * inv_rate_sq;
    }
    else
    {
        float sin_yaw = sinf(yaw);
        float cos_yaw = cosf(yaw);
        float dt_sq_half = 0.5f * dt * dt;

        state[CTRV_X] += speed * sin_yaw * dt;
        state[CTRV_Y] += speed * cos_yaw * dt;

        transition[CTRV_X][CTRV_V] = sin_yaw * dt;
        transition[CTRV_X][CTRV_YAW] = speed * cos_yaw * dt;
        transition[CTRV_X][CTRV_YAW_RATE] = speed * cos_yaw * dt_sq_half;

        transition[CTRV_Y][CTRV_V] = cos_yaw * dt;
        transition[CTRV_Y][CTRV_YAW] = -speed * sin_yaw * dt;
        transition[CTRV_Y][CTRV_YAW_RATE] = -speed * sin_yaw * dt_sq_half;
    }

    state[CTRV_YAW] = normalize_angle(yaw_next);
    transition[CTRV_YAW][CTRV_YAW_RATE] = dt;

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        for (j = 0; j < CTRV_STATE_DIM; j++)
        {
            for (k = 0; k < CTRV_STATE_DIM; k++)
            {
                temp[i][j] += transition[i][k] * covariance[k][j];
            }
        }
    }

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        for (j = 0; j < CTRV_STATE_DIM; j++)
        {
            for (k = 0; k < CTRV_STATE_DIM; k++)
            {
                new_covariance[i][j] += temp[i][k] * transition[j][k];
            }
        }
    }

    {
        float acceleration_variance = CTRV_PROCESS_ACCEL_STD_MPS2 * CTRV_PROCESS_ACCEL_STD_MPS2;
        float yaw_acceleration_variance = CTRV_PROCESS_YAW_ACCEL_STD_RAD_S2 * CTRV_PROCESS_YAW_ACCEL_STD_RAD_S2;
        float dt_squared = dt * dt;
        float dt_fourth = dt_squared * dt_squared;

        new_covariance[CTRV_X][CTRV_X] += 0.25f * acceleration_variance * dt_fourth;
        new_covariance[CTRV_Y][CTRV_Y] += 0.25f * acceleration_variance * dt_fourth;
        new_covariance[CTRV_V][CTRV_V] += acceleration_variance * dt_squared;
        new_covariance[CTRV_YAW][CTRV_YAW] += 0.25f * yaw_acceleration_variance * dt_fourth;
        new_covariance[CTRV_YAW_RATE][CTRV_YAW_RATE] += yaw_acceleration_variance * dt_squared;
    }

    memcpy(covariance, new_covariance, sizeof(covariance));
}

static void scalar_update(uint8 measurement_index, float measurement,
                          float variance, uint8 angle_measurement)
{
    float gain[CTRV_STATE_DIM];
    float covariance_row[CTRV_STATE_DIM];
    float innovation = measurement - state[measurement_index];
    float innovation_covariance = covariance[measurement_index][measurement_index] + variance;
    uint8 i;
    uint8 j;

    if (angle_measurement)
    {
        innovation = normalize_angle(innovation);
    }

    if (innovation_covariance < 1.0e-9f)
    {
        return;
    }

    for (j = 0; j < CTRV_STATE_DIM; j++)
    {
        covariance_row[j] = covariance[measurement_index][j];
    }

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        gain[i] = covariance[i][measurement_index] / innovation_covariance;
        state[i] += gain[i] * innovation;
    }

    state[CTRV_YAW] = normalize_angle(state[CTRV_YAW]);

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        for (j = 0; j < CTRV_STATE_DIM; j++)
        {
            covariance[i][j] -= gain[i] * covariance_row[j];
        }
    }
}

static uint8 position_update(double latitude, double longitude, float std_m)
{
    float measured_x;
    float measured_y;
    float innovation_x;
    float innovation_y;
    float variance = std_m * std_m;
    float s00;
    float s01;
    float s10;
    float s11;
    float determinant;
    float inverse00;
    float inverse01;
    float inverse10;
    float inverse11;
    float nis;
    float gain[CTRV_STATE_DIM][2];
    float old_covariance[CTRV_STATE_DIM][CTRV_STATE_DIM];
    uint8 i;
    uint8 j;

    gnss_to_local(latitude, longitude, &measured_x, &measured_y);
    innovation_x = measured_x - state[CTRV_X];
    innovation_y = measured_y - state[CTRV_Y];

    s00 = covariance[CTRV_X][CTRV_X] + variance;
    s01 = covariance[CTRV_X][CTRV_Y];
    s10 = covariance[CTRV_Y][CTRV_X];
    s11 = covariance[CTRV_Y][CTRV_Y] + variance;

    determinant = s00 * s11 - s01 * s10;
    if (fabsf(determinant) < 1.0e-9f)
    {
        return 0;
    }

    inverse00 = s11 / determinant;
    inverse01 = -s01 / determinant;
    inverse10 = -s10 / determinant;
    inverse11 = s00 / determinant;

    /*
     * GNSS innovation gating.  The threshold is fixed, while the equivalent
     * distance gate changes automatically with prediction covariance P and
     * GNSS measurement covariance R through S = HPH' + R.
     */
    nis = innovation_x * (inverse00 * innovation_x + inverse01 * innovation_y)
        + innovation_y * (inverse10 * innovation_x + inverse11 * innovation_y);

    if (nis > CTRV_GNSS_NIS_GATE)
    {
        return 0;
    }

    memcpy(old_covariance, covariance, sizeof(covariance));

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        gain[i][0] = old_covariance[i][CTRV_X] * inverse00 + old_covariance[i][CTRV_Y] * inverse10;
        gain[i][1] = old_covariance[i][CTRV_X] * inverse01 + old_covariance[i][CTRV_Y] * inverse11;
        state[i] += gain[i][0] * innovation_x + gain[i][1] * innovation_y;
    }

    state[CTRV_YAW] = normalize_angle(state[CTRV_YAW]);

    for (i = 0; i < CTRV_STATE_DIM; i++)
    {
        for (j = 0; j < CTRV_STATE_DIM; j++)
        {
            covariance[i][j] = old_covariance[i][j]
                               - gain[i][0] * old_covariance[CTRV_X][j]
                               - gain[i][1] * old_covariance[CTRV_Y][j];
        }
    }

    return 1;
}

void ctrv_ekf_timer_update(void)
{
    float speed_mps = encoder_speed_mps;
    float yaw_rad = quat.yaw * DEG_TO_RAD;
    float yaw_rate_rad_s = quaternion_yaw_rate_rad_s;
    uint8 has_new_gnss = gnss_update_pending;
    uint8 gps_state = pending_gnss_state;
    double latitude = pending_latitude;
    double longitude = pending_longitude;

    if (has_new_gnss)
    {
        gnss_update_pending = 0;
    }

    if (!ctrv_ekf_initialized)
    {
        if (has_new_gnss)
        {
            if (gps_state)
            {
                double average_latitude;
                double average_longitude;

                if (collect_origin_sample(latitude, longitude,
                                          &average_latitude, &average_longitude))
                {
                    initialize_filter(average_latitude, average_longitude,
                                      speed_mps, yaw_rad, yaw_rate_rad_s);
                }
            }
            else
            {
                reset_origin_collection();
            }
        }
        return;
    }

    predict(CTRV_EKF_DT_S);
    scalar_update(CTRV_V, speed_mps,
                  CTRV_ENCODER_SPEED_STD_MPS * CTRV_ENCODER_SPEED_STD_MPS, 0);
    scalar_update(CTRV_YAW, yaw_rad,
                  CTRV_IMU_YAW_STD_RAD * CTRV_IMU_YAW_STD_RAD, 1);
    scalar_update(CTRV_YAW_RATE, yaw_rate_rad_s,
                  CTRV_GYRO_STD_RAD_S * CTRV_GYRO_STD_RAD_S, 0);

    if (has_new_gnss && gps_state)
    {
        /* position_update compares this GNSS sample with the current
         * pre-GNSS EKF prediction by means of the NIS gate. */
        (void)position_update(latitude, longitude, CTRV_GNSS_POSITION_STD_M);
    }

    publish_output();
}

double ctrv_ekf_get_latitude(void)
{
    return ctrv_ekf_position_valid ? ctrv_ekf_latitude : gnss.latitude;
}

double ctrv_ekf_get_longitude(void)
{
    return ctrv_ekf_position_valid ? ctrv_ekf_longitude : gnss.longitude;
}
