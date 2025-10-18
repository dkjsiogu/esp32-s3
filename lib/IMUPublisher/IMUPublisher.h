#ifndef IMU_PUBLISHER_H
#define IMU_PUBLISHER_H

#include <Arduino.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <sensor_msgs/msg/imu.h>
#include "ICM42688Sensor.h"
#include "MicroROSManager.h"

/**
 * @brief IMU 数据发布者类
 * 
 * 负责将 IMU 传感器数据发布到 ROS2 话题
 */
class IMUPublisher {
public:
    /**
     * @brief 构造函数
     * @param ros_manager MicroROS 管理器引用
     * @param topic_name 话题名称
     * @param frame_id 坐标系 ID
     */
    IMUPublisher(MicroROSManager& ros_manager, const char* topic_name, const char* frame_id);

    /**
     * @brief 析构函数
     */
    ~IMUPublisher();

    /**
     * @brief 初始化发布者
     * @return true 初始化成功, false 初始化失败
     */
    bool begin();

    /**
     * @brief 发布 IMU 数据
     * @param sensor IMU 传感器对象
     * @return true 发布成功, false 发布失败
     */
    bool publish(const ICM42688Sensor& sensor);

    /**
     * @brief 设置定时发布
     * @param interval_ms 发布间隔（毫秒）
     * @return true 设置成功, false 设置失败
     */
    bool setupTimer(uint32_t interval_ms);

    /**
     * @brief 获取发布者引用
     */
    rcl_publisher_t* getPublisher() { return &_publisher; }

    /**
     * @brief 获取定时器引用
     */
    rcl_timer_t* getTimer() { return &_timer; }

private:
    MicroROSManager& _ros_manager;
    const char* _topic_name;
    const char* _frame_id;
    
    rcl_publisher_t _publisher;
    rcl_timer_t _timer;
    sensor_msgs__msg__Imu _imu_msg;
    
    bool _initialized;
    bool _timer_initialized;

    /**
     * @brief 初始化 IMU 消息结构
     */
    void initializeMessage();

    /**
     * @brief 填充 IMU 消息数据
     */
    void fillMessage(const ICM42688Sensor& sensor);
};

#endif // IMU_PUBLISHER_H
