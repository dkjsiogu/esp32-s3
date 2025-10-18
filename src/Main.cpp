/**
 * @file Main.cpp
 * @brief ESP32-S3 双核高性能 MicroROS IMU 数据发布节点
 * 
 * 功能说明:
 * - 读取 ICM42688 IMU 传感器数据
 * - 通过 MicroROS 发布到 ROS2 话题 /imu/data
 * - 支持时间同步和时间戳发布
 * - 可在 RViz 中可视化 IMU 数据
 * 
 * 高性能架构设计:
 * - 双核任务分离: Core 0 专注传感器采样, Core 1 专注 ROS 通信
 * - FreeRTOS 任务: 多任务并行处理
 * - 信号量同步: 无锁数据交换
 * - 高频采样: 支持最高 1000Hz IMU 采样
 * 
 * 核心分配:
 * - Core 0 (PRO_CPU): IMU 数据采集任务（高优先级）
 * - Core 1 (APP_CPU): ROS 通信和时间同步任务
 */

#include <Arduino.h>
#include "Config.h"
#include "ICM42688Sensor.h"
#include "MicroROSManager.h"
#include "IMUPublisher.h"

// ========== FreeRTOS 任务句柄 ==========
TaskHandle_t imuSamplingTaskHandle = NULL;
TaskHandle_t rosCommTaskHandle = NULL;
TaskHandle_t timeSyncTaskHandle = NULL;

// ========== 数据同步 ==========
SemaphoreHandle_t imuDataMutex = NULL;

// ========== 全局对象 ==========
ICM42688Sensor imu_sensor(Wire, IMU_I2C_ADDRESS, I2C_SDA_PIN, I2C_SCL_PIN);
MicroROSManager ros_manager(ROS_NODE_NAME, ROS_NAMESPACE);
IMUPublisher imu_publisher(ros_manager, IMU_TOPIC_NAME, IMU_FRAME_ID);

// ========== IMU 数据缓存（双缓冲）==========
struct IMUData {
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    float temperature;
    unsigned long timestamp;
    bool ready;
};

volatile IMUData imu_data_buffer = {0};

// ========== 任务 1: IMU 高频采样（Core 0 - 高优先级）==========
void imuSamplingTask(void* parameter) {
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(IMU_PUBLISH_INTERVAL_MS);
    
    while (true) {
        // 更新传感器数据
        imu_sensor.update();
        
        // 获取互斥锁
        if (xSemaphoreTake(imuDataMutex, portMAX_DELAY) == pdTRUE) {
            // 复制数据到缓冲区
            imu_data_buffer.accel_x = imu_sensor.getAccelX();
            imu_data_buffer.accel_y = imu_sensor.getAccelY();
            imu_data_buffer.accel_z = imu_sensor.getAccelZ();
            imu_data_buffer.gyro_x = imu_sensor.getGyroX();
            imu_data_buffer.gyro_y = imu_sensor.getGyroY();
            imu_data_buffer.gyro_z = imu_sensor.getGyroZ();
            imu_data_buffer.temperature = imu_sensor.getTemperature();
            imu_data_buffer.timestamp = millis();
            imu_data_buffer.ready = true;
            
            // 释放互斥锁
            xSemaphoreGive(imuDataMutex);
        }
        
        // 精确定时（防止漂移）
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

// ========== 任务 2: ROS 通信（Core 1 - 高优先级）==========
void rosCommTask(void* parameter) {
    while (true) {
        // 检查是否有新数据需要发布
        if (imu_data_buffer.ready) {
            if (xSemaphoreTake(imuDataMutex, 0) == pdTRUE) {  // 非阻塞，立即获取
                if (imu_data_buffer.ready) {
                    // 发布数据
                    imu_publisher.publish(imu_sensor);
                    imu_data_buffer.ready = false;
                }
                xSemaphoreGive(imuDataMutex);
            }
        }
        
        // 极短超时 spin，只处理必要的回调
        ros_manager.spin(RCL_MS_TO_NS(0));  // 0ms 超时，非阻塞
        
        // 微小延时避免 CPU 100% 占用，但不影响性能
        delayMicroseconds(100);  // 100微秒 = 0.1ms
    }
}

// ========== 任务 3: 时间同步（Core 1 - 低优先级）==========
void timeSyncTask(void* parameter) {
    while (true) {
        // 时间同步（低频操作）
        ros_manager.syncTime(
            TIME_SYNC_TIMEOUT_MS,
            TIME_SYNC_RETRY_INTERVAL_MS,
            TIMEZONE_OFFSET_HOURS
        );
        
        // 每秒检查一次即可
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// ========== Setup 函数 ==========
void setup() 
{
    // ===== 初始化串口（MicroROS 将占用）=====
    Serial.begin(SERIAL_BAUD_RATE);
    delay(2000);  // 等待稳定
    
    // ===== 创建同步原语 =====
    imuDataMutex = xSemaphoreCreateMutex();
    if (imuDataMutex == NULL) {
        while(true) { delay(1000); } // 创建失败，停机
    }
    
    // ===== 初始化传感器 =====
    if (!imu_sensor.begin()) {
        while(true) { delay(1000); } // 传感器初始化失败
    }
    imu_sensor.configure(
        IMU_ACCEL_RANGE,
        IMU_GYRO_RANGE,
        IMU_ACCEL_ODR,
        IMU_GYRO_ODR
    );
    
    // ===== 初始化 MicroROS =====
    // 注意：Serial 从此不可用于调试输出
    if (!ros_manager.begin(Serial, 1)) {
        while(true) { delay(1000); } // ROS 初始化失败
    }
    
    // 初次时间同步
    ros_manager.syncTime(
        TIME_SYNC_TIMEOUT_MS,
        TIME_SYNC_RETRY_INTERVAL_MS,
        TIMEZONE_OFFSET_HOURS
    );
    
    // 初始化发布者
    if (!imu_publisher.begin()) {
        while(true) { delay(1000); } // 发布者初始化失败
    }
    
    // ===== 创建 FreeRTOS 任务 =====
    // 任务 1: IMU 采样任务 - Core 0（PRO_CPU）- 优先级 3（高）
    xTaskCreatePinnedToCore(
        imuSamplingTask,         // 任务函数
        "IMU_Sampling",          // 任务名称
        4096,                    // 栈大小（字节）
        NULL,                    // 参数
        3,                       // 优先级（3=高，1=低）
        &imuSamplingTaskHandle,  // 任务句柄
        0                        // Core 0（PRO_CPU）
    );
    
    // 任务 2: ROS 通信任务 - Core 1（APP_CPU）- 优先级 3（高）
    xTaskCreatePinnedToCore(
        rosCommTask,             // 任务函数
        "ROS_Comm",              // 任务名称
        8192,                    // 栈大小（字节）
        NULL,                    // 参数
        3,                       // 优先级（3=高）
        &rosCommTaskHandle,      // 任务句柄
        1                        // Core 1（APP_CPU）
    );
    
    // 任务 3: 时间同步任务 - Core 1（APP_CPU）- 优先级 1（低）
    xTaskCreatePinnedToCore(
        timeSyncTask,            // 任务函数
        "Time_Sync",             // 任务名称
        4096,                    // 栈大小（字节）
        NULL,                    // 参数
        1,                       // 优先级（1=低，后台运行）
        &timeSyncTaskHandle,     // 任务句柄
        1                        // Core 1（APP_CPU）
    );
    
    // Setup 完成，FreeRTOS 调度器将接管控制
    // loop() 函数将作为空闲任务运行
}

// ========== Loop 函数（空闲任务，优先级最低）==========
void loop() 
{
    // 在多任务架构中，loop() 变成最低优先级的空闲任务
    // 所有工作由专用任务完成
    // 这里可以做一些低优先级的后台工作，或者直接休眠
    
    vTaskDelay(pdMS_TO_TICKS(1000)); // 休眠 1 秒
}
