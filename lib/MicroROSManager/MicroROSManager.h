#ifndef MICROROS_MANAGER_H
#define MICROROS_MANAGER_H

#include <Arduino.h>
#include <micro_ros_platformio.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <TimeLib.h>

/**
 * @brief MicroROS 管理类
 * 
 * 负责 MicroROS 的初始化、时间同步和执行器管理
 */
class MicroROSManager {
public:
    /**
     * @brief 构造函数
     * @param node_name ROS 节点名称
     * @param node_namespace ROS 节点命名空间
     */
    MicroROSManager(const char* node_name, const char* node_namespace);

    /**
     * @brief 析构函数
     */
    ~MicroROSManager();

    /**
     * @brief 初始化 MicroROS
     * @param serial_port 串口对象引用 (支持 HardwareSerial 和 HWCDC)
     * @param max_timers 最大定时器数量
     * @return true 初始化成功, false 初始化失败
     */
    template<typename SerialType>
    bool begin(SerialType& serial_port, size_t max_timers = 2);

    /**
     * @brief 执行一次 ROS 循环（处理回调）
     * @param timeout_ns 超时时间（纳秒）
     */
    void spin(uint64_t timeout_ns = RCL_MS_TO_NS(100));

    /**
     * @brief 同步时间
     * @param timeout_ms 超时时间（毫秒）
     * @param retry_interval_ms 重试间隔（毫秒）
     * @param timezone_offset_hours 时区偏移（小时）
     */
    void syncTime(int timeout_ms, unsigned long retry_interval_ms, int timezone_offset_hours);

    /**
     * @brief 检查时间是否已同步
     */
    bool isTimeSynchronized() const;

    /**
     * @brief 获取当前时间戳（毫秒）
     */
    int64_t getTimeMillis() const;

    /**
     * @brief 获取格式化的时间字符串
     */
    String getFormattedTime() const;

    /**
     * @brief 获取支持对象引用
     */
    rclc_support_t* getSupport() { return &_support; }

    /**
     * @brief 获取节点引用
     */
    rcl_node_t* getNode() { return &_node; }

    /**
     * @brief 获取执行器引用
     */
    rclc_executor_t* getExecutor() { return &_executor; }

    /**
     * @brief 获取分配器引用
     */
    rcl_allocator_t* getAllocator() { return &_allocator; }

private:
    const char* _node_name;
    const char* _node_namespace;
    
    rclc_support_t _support;
    rcl_node_t _node;
    rclc_executor_t _executor;
    rcl_allocator_t _allocator;
    
    bool _initialized;
    unsigned long _last_sync_attempt;
    int _timezone_offset_hours;
};

// Template implementation must be in header file
template<typename SerialType>
bool MicroROSManager::begin(SerialType& serial_port, size_t max_timers) {
    // 设置通过串口进行 MicroROS 通信
    // 注意：调用此函数后 Serial 将被 MicroROS 占用，不可再用于调试输出
    set_microros_serial_transports(serial_port);
    delay(2000);
    
    // 初始化内存分配器
    _allocator = rcl_get_default_allocator();
    
    // 创建初始化选项
    rcl_ret_t ret = rclc_support_init(&_support, 0, NULL, &_allocator);
    if (ret != RCL_RET_OK) {
        return false;
    }
    
    // 创建节点
    ret = rclc_node_init_default(&_node, _node_name, _node_namespace, &_support);
    if (ret != RCL_RET_OK) {
        return false;
    }
    
    // 创建执行器
    ret = rclc_executor_init(&_executor, &_support.context, max_timers, &_allocator);
    if (ret != RCL_RET_OK) {
        return false;
    }
    
    _initialized = true;
    return true;
}

#endif // MICROROS_MANAGER_H
