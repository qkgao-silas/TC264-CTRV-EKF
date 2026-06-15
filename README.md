# CTRV-EKF for AURIX Embedded Navigation

> A 5-state CTRV-EKF embedded navigation project for an AURIX platform, fusing **GNSS + wheel encoder + IMU yaw / yaw rate** to provide smoother and more robust vehicle localization for path tracking and closed-loop control.

## 1. Project Overview

This project implements a **5-state Extended Kalman Filter (EKF)** based on the **CTRV (Constant Turn Rate and Velocity)** motion model. It is designed for an embedded vehicle navigation system and integrates multiple sensors:

- **GNSS**: provides global position measurements (latitude / longitude)
- **Wheel encoder**: provides vehicle speed estimation
- **IMU**: provides yaw and yaw-rate observations

Compared with directly using raw GNSS, this solution adds:

- high-rate model prediction
- multi-sensor fusion
- GNSS innovation gating based on **NIS (Normalized Innovation Squared)**
- filtered position output for downstream navigation and control modules

The repository contains the application source code, project configuration, linker script, and documentation. Platform and third-party libraries are distributed separately through GitHub Releases and must be restored before building.

---

## 2. Core Features

- **5-state CTRV-EKF**
  - State vector: `x = [x, y, v, yaw, yaw_rate]^T`
- **High-rate prediction**
  - The EKF timer update runs every **5 ms** in the PIT interrupt
- **Multi-source fusion**
  - Wheel encoder speed update
  - IMU yaw update
  - IMU yaw-rate update
  - GNSS 2D position update
- **Robust GNSS gating**
  - GNSS position measurements are accepted / rejected using **NIS gate**
  - Avoids directly using a fixed distance threshold against the last accepted GNSS sample
- **Local tangent coordinate frame**
  - Uses averaged GNSS samples to establish a local coordinate origin
  - Converts latitude / longitude into local `x-y` coordinates for filtering
- **Direct integration with motion control**
  - Filtered latitude / longitude are already used by the control logic in `main_control.c`

---

## 3. System Architecture Diagram

The following diagram summarizes the runtime data flow of the project, from sensors and interrupts to preprocessing, CTRV-EKF fusion, and application-layer navigation / control.

![CTRV-EKF System Architecture](docs/ctrv_ekf_system_diagram.png)

### Architecture Notes

1. **Sensor layer** collects GNSS, wheel encoder, and IMU data.
2. **Scheduling layer** handles GNSS UART reception and the 5 ms periodic EKF update.
3. **Preprocessing layer** converts raw sensor data into filter-ready observations:
   - `quaternion_update()` outputs yaw and yaw-rate related attitude information
   - `encoder_get_journey_speed()` computes encoder speed
   - `gnss_data_parse()` parses new GNSS frames
4. **Initialization layer** waits for enough valid GNSS samples to establish a local coordinate origin.
5. **CTRV-EKF core** runs prediction and measurement updates.
6. **Application layer** consumes the filtered state for path tracking, steering, speed control, and debug display.

---

## 4. EKF Design Summary

### 4.1 State Definition

The EKF state is defined as:

```text
x = [x, y, v, yaw, yaw_rate]^T
```

Where:

- `x, y`: local planar position in meters
- `v`: vehicle speed in m/s
- `yaw`: heading angle in radians
- `yaw_rate`: yaw angular velocity in rad/s

### 4.2 Prediction Model

The project uses the **CTRV motion model**:

- if `|yaw_rate|` is sufficiently large, the curved-motion form is used
- if `|yaw_rate|` is near zero, the straight-motion approximation is used

The EKF prediction step updates:

- state propagation
- Jacobian-based covariance propagation
- process noise injection

### 4.3 Measurement Updates

Three scalar measurement updates are executed after prediction:

1. **Speed update** from wheel encoder
2. **Yaw update** from the attitude solution
3. **Yaw-rate update** from IMU-derived yaw-rate information

When a new valid GNSS sample arrives, a **2D position measurement update** is attempted.

### 4.4 GNSS Gating Strategy

GNSS position measurements are not accepted blindly. The code computes:

```text
NIS = innovation^T * S^-1 * innovation
```

and compares it with a fixed threshold:

- `CTRV_GNSS_NIS_GATE = 9.21`

This means the acceptance region adapts automatically with the predicted covariance `P` and measurement covariance `R`, which is generally more robust than a simple fixed Euclidean distance threshold.

### 4.5 Initialization Logic

Before the EKF is initialized, the code:

- waits for valid GNSS data
- collects **10 consecutive origin samples**
- requires that adjacent origin samples do not jump by more than **2.0 m**
- averages the collected samples to define the local coordinate origin

After that, the filter is initialized and starts producing filtered outputs.

---

## 5. Important Parameters

The following parameters are defined in `code/ctrv_ekf.h`:

| Parameter | Value | Description |
|---|---:|---|
| `CTRV_EKF_DT_S` | `0.005f` | EKF update period (5 ms) |
| `CTRV_WHEEL_DIAMETER_M` | `0.072f` | wheel diameter |
| `CTRV_WHEEL_COUNTS_PER_REVOLUTION` | `2600.0f` | encoder counts per wheel revolution |
| `CTRV_GNSS_ORIGIN_SAMPLE_COUNT` | `10U` | GNSS samples used for origin initialization |
| `CTRV_GNSS_ORIGIN_MAX_STEP_M` | `2.0f` | max step during origin sample collection |
| `CTRV_GNSS_NIS_GATE` | `9.21f` | GNSS NIS gate threshold |
| `CTRV_PROCESS_ACCEL_STD_MPS2` | `1.0f` | process acceleration std |
| `CTRV_PROCESS_YAW_ACCEL_STD_RAD_S2` | `2.0f` | process yaw-acceleration std |
| `CTRV_GNSS_POSITION_STD_M` | `1.50f` | GNSS position std |
| `CTRV_ENCODER_SPEED_STD_MPS` | `0.12f` | encoder speed std |
| `CTRV_IMU_YAW_STD_RAD` | `3 deg` | yaw measurement std |
| `CTRV_GYRO_STD_RAD_S` | `5 deg/s` | yaw-rate measurement std |

---

## 6. Code Structure

```text
TC264-CTRV-EKF/
├── code/                         # core application code
│   ├── ctrv_ekf.c/.h            # CTRV-EKF core
│   ├── gps.c/.h                 # GNSS-related logic
│   ├── main_control.c/.h        # navigation / control logic
│   ├── menu.c/.h                # menu logic
│   ├── peripherals.c/.h         # peripheral initialization / wrappers
│   └── key.c/.h                 # key input logic
│
├── user/                         # user-layer entry / ISR
│   ├── cpu0_main.c              # main loop
│   ├── cpu1_main.c              # secondary core entry
│   ├── isr.c/.h                 # interrupt service routines
│   └── isr_config.h             # ISR config
│
├── libraries/
│   └── README.md                 # library download and restoration guide
│
├── docs/
│   └── ctrv_ekf_system_diagram.png
│
├── .cproject                     # IDE project configuration
├── .project                      # IDE project metadata
├── Lcf_Tasking_Tricore_Tc.lsl    # linker script
├── README.md
├── LICENSE
└── .gitignore
```

---

## 7. Runtime Flow

### 7.1 Main Loop

In `user/cpu0_main.c`:

- initialize clock, debug, and vehicle hardware
- configure periodic interrupts
- parse GNSS data when `gnss_flag` is set
- call `ctrv_ekf_notify_gnss()` when a valid GNSS frame is available
- run menu, key, and optional debug output logic

### 7.2 5 ms EKF Update

In `user/isr.c`, the PIT interrupt:

- reads IMU gyro and accelerometer
- updates quaternion / yaw information
- reads encoder speed
- calls `ctrv_ekf_timer_update()`

### 7.3 EKF Output Usage

The filtered output is published through:

- `ctrv_ekf_output`
- `ctrv_ekf_latitude`
- `ctrv_ekf_longitude`
- `ctrv_ekf_get_latitude()`
- `ctrv_ekf_get_longitude()`

These filtered positions are used by the higher-level navigation logic in `main_control.c`.

---

## 8. Development / Build Notes

The platform and third-party libraries are not committed directly to this repository.

Before importing or compiling the project:

1. Open the repository's **Releases** page.
2. Download the library archive attached to the corresponding release.
3. Extract it into the project root directory.
4. Confirm that `libraries/infineon_libraries/` and the corresponding `zf_*` directories exist.
5. Import the project using the provided `.project` and `.cproject` files.
6. Verify the local compiler, debugger, linker, and board configuration.

Expected local structure after restoring the libraries:

```text
TC264-CTRV-EKF/
├── code/
├── user/
├── libraries/
│   ├── infineon_libraries/
│   ├── zf_common/
│   ├── zf_driver/
│   ├── zf_device/
│   ├── zf_components/
│   └── doc/
├── .project
├── .cproject
└── Lcf_Tasking_Tricore_Tc.lsl
```

Because the project originates from a Windows environment, use a ZIP tool that preserves filenames when transferring the separately distributed library package between systems.

---

## 9. GitHub Upload Notes

This source-only repository is suitable for GitHub upload, especially for:

- project display
- algorithm demonstration
- postgraduate interview / portfolio presentation
- later iterative development

The added `.gitignore` helps avoid committing common generated files such as:

- `.ads/` and winIDEA workspace files
- `*.log`
- `*.xgrf`, `*.xjrf`, `*.xqrf`
- build outputs, compressed packages, and temporary files

If you want to make the repository even more presentation-oriented in the future, you can optionally:

- add test logs or screenshots
- add mathematical derivation notes for CTRV-EKF
- add a short demo video or GIF
- add a section describing the hardware platform and sensor wiring

---

## 10. License

This repository is released under the **GNU General Public License v3.0**. See [LICENSE](LICENSE) for details.

> Note: some included third-party libraries may carry their own upstream licenses or usage terms. Please check the corresponding library directories if you plan to redistribute or modify those parts independently.

---

## 11. Recommended Citation / Project Description

If you want a short description for GitHub or your resume, you may use:

> Embedded 5-state CTRV-EKF navigation project for AURIX, fusing GNSS, wheel encoder, and IMU yaw information to provide robust vehicle localization and filtered position output for path tracking and closed-loop control.

