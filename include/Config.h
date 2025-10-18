#ifndef CONFIG_H
#define CONFIG_H

// ========== 调试配置 ==========
// 注意: MicroROS 会占用 Serial，启用调试会导致通信问题
// 建议: 调试时设为 1，正常运行时设为 0
#define ENABLE_DEBUG_OUTPUT 0

#if ENABLE_DEBUG_OUTPUT
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
  #define DEBUG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif

// ========== I2C 配置 ==========
#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9
#define IMU_I2C_ADDRESS 0x69  // AD0 接 3.3V

// ========== 串口配置 ==========
#define SERIAL_BAUD_RATE 921600

// ========== IMU 传感器配置 ==========
#define IMU_ACCEL_RANGE ICM42688::gpm8     // 加速度计量程 ±8g
#define IMU_GYRO_RANGE ICM42688::dps500    // 陀螺仪量程 ±500 度/秒
#define IMU_ACCEL_ODR ICM42688::odr1k      // 加速度计输出速率 1000Hz
#define IMU_GYRO_ODR ICM42688::odr1k       // 陀螺仪输出速率 1000Hz

// ========== ROS 配置 ==========
#define ROS_NODE_NAME "imu_publisher_node"
#define ROS_NAMESPACE ""
#define IMU_TOPIC_NAME "imu/data"
#define TIME_TOPIC_NAME "microros_time"
#define IMU_FRAME_ID "imu_link"

// ========== 定时配置 ==========
#define IMU_PUBLISH_INTERVAL_MS 1         // IMU 发布间隔 (1ms = 1000Hz)
#define TIME_PUBLISH_INTERVAL_MS 1000     // 时间发布间隔 (1000ms = 1Hz)
#define TIME_SYNC_TIMEOUT_MS 1000         // 时间同步超时
#define TIME_SYNC_RETRY_INTERVAL_MS 5000  // 时间同步重试间隔

// ========== 时区配置 ==========
#define TIMEZONE_OFFSET_HOURS 8  // 北京时间 UTC+8

#endif // CONFIG_H
