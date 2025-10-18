/**
 * @file Main.cpp
 * @brief ESP32-S3 MicroROS IMU 数据发布节点
 * 
 * 功能说明:
 * - 读取 ICM42688 IMU 传感器数据
 * - 通过 MicroROS 发布到 ROS2 话题 /imu/data
 * - 支持时间同步和时间戳发布
 * - 可在 RViz 中可视化 IMU 数据
 * 
 * 架构设计:
 * - ICM42688Sensor: 传感器硬件抽象层
 * - MicroROSManager: ROS 节点和通信管理
 * - IMUPublisher: IMU 数据发布者
 * - Config.h: 统一配置管理
 */

#include <Arduino.h>
#include "Config.h"
#include "ICM42688Sensor.h"
#include "MicroROSManager.h"
#include "IMUPublisher.h"

// ========== 全局对象 ==========
ICM42688Sensor imu_sensor(Wire, IMU_I2C_ADDRESS, I2C_SDA_PIN, I2C_SCL_PIN);
MicroROSManager ros_manager(ROS_NODE_NAME, ROS_NAMESPACE);
IMUPublisher imu_publisher(ros_manager, IMU_TOPIC_NAME, IMU_FRAME_ID);

// 定时器必须是全局变量，避免被销毁
rcl_timer_t imu_timer;

// ========== 定时器回调 ==========
void imu_timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
  (void)last_call_time;
  (void)timer;
  
  // 更新传感器数据
  imu_sensor.update();
  
  // 发布 IMU 数据
  imu_publisher.publish(imu_sensor);
  
  // 注意: 不要在这里使用 Serial.print，会干扰 MicroROS 通信
}


void setup()
{
  // ========== 1. 初始化串口（MicroROS 将占用）==========
  Serial.begin(SERIAL_BAUD_RATE);
  delay(2000);  // 等待稳定
  
  // ========== 2. 初始化 IMU 传感器 ==========
  if (!imu_sensor.begin()) {
    // 初始化失败，进入无限循环
    while(1) { delay(100); }
  }
  
  imu_sensor.configure(
    IMU_ACCEL_RANGE,
    IMU_GYRO_RANGE,
    IMU_ACCEL_ODR,
    IMU_GYRO_ODR
  );
  
  // ========== 3. 初始化 MicroROS ==========
  if (!ros_manager.begin(Serial, 1)) {
    while(1) { delay(100); }
  }
  
  // ========== 4. 初始化 IMU 发布者 ==========
  if (!imu_publisher.begin()) {
    while(1) { delay(100); }
  }
  
  // ========== 5. 创建定时器 ==========
  rcl_ret_t ret = rclc_timer_init_default(
    &imu_timer, 
    ros_manager.getSupport(),
    RCL_MS_TO_NS(IMU_PUBLISH_INTERVAL_MS),
    imu_timer_callback
  );
  
  if (ret != RCL_RET_OK) {
    while(1) { delay(100); }
  }
  
  // 将定时器添加到执行器
  rclc_executor_add_timer(ros_manager.getExecutor(), &imu_timer);
  
  // 初始化完成（无 Serial 输出，避免干扰 MicroROS）
}



void loop()
{
  // ========== 1. 执行 ROS 回调 ==========
  ros_manager.spin(RCL_MS_TO_NS(100));
  
  // ========== 2. 时间同步 ==========
  ros_manager.syncTime(
    TIME_SYNC_TIMEOUT_MS,
    TIME_SYNC_RETRY_INTERVAL_MS,
    TIMEZONE_OFFSET_HOURS
  );
  
  // 注意: 不要在这里使用 Serial.print，会干扰 MicroROS 通信
  
  delay(10);
}
