#include "IMUPublisher.h"

IMUPublisher::IMUPublisher(MicroROSManager& ros_manager, const char* topic_name, const char* frame_id)
    : _ros_manager(ros_manager)
    , _topic_name(topic_name)
    , _frame_id(frame_id)
    , _initialized(false)
    , _timer_initialized(false)
{
}

IMUPublisher::~IMUPublisher() {
    if (_initialized) {
        rcl_publisher_fini(&_publisher, _ros_manager.getNode());
    }
    if (_timer_initialized) {
        rcl_timer_fini(&_timer);
    }
}

bool IMUPublisher::begin() {
    // 创建发布者
    rcl_ret_t ret = rclc_publisher_init_default(
        &_publisher,
        _ros_manager.getNode(),
        ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, Imu),
        _topic_name
    );
    
    if (ret != RCL_RET_OK) {
        return false;
    }
    
    // 初始化消息
    initializeMessage();
    
    _initialized = true;
    return true;
}

void IMUPublisher::initializeMessage() {
    // 设置消息头
    _imu_msg.header.frame_id.data = (char*)_frame_id;
    _imu_msg.header.frame_id.size = strlen(_frame_id);
    _imu_msg.header.frame_id.capacity = strlen(_frame_id) + 1;
    
    // 初始化协方差矩阵
    // 角速度协方差（未知设为 -1）
    for (int i = 0; i < 9; i++) {
        _imu_msg.angular_velocity_covariance[i] = 0;
    }
    _imu_msg.angular_velocity_covariance[0] = 0.01;  // x 轴方差
    _imu_msg.angular_velocity_covariance[4] = 0.01;  // y 轴方差
    _imu_msg.angular_velocity_covariance[8] = 0.01;  // z 轴方差
    
    // 线性加速度协方差
    for (int i = 0; i < 9; i++) {
        _imu_msg.linear_acceleration_covariance[i] = 0;
    }
    _imu_msg.linear_acceleration_covariance[0] = 0.01;  // x 轴方差
    _imu_msg.linear_acceleration_covariance[4] = 0.01;  // y 轴方差
    _imu_msg.linear_acceleration_covariance[8] = 0.01;  // z 轴方差
    
    // 方向协方差（无方向传感器，设为 -1）
    for (int i = 0; i < 9; i++) {
        _imu_msg.orientation_covariance[i] = 0;
    }
    _imu_msg.orientation_covariance[0] = -1;
    
    // 初始化方向四元数（无效值）
    _imu_msg.orientation.x = 0;
    _imu_msg.orientation.y = 0;
    _imu_msg.orientation.z = 0;
    _imu_msg.orientation.w = 0;
}

void IMUPublisher::fillMessage(const ICM42688Sensor& sensor) {
    // 更新时间戳
    if (_ros_manager.isTimeSynchronized()) {
        int64_t time_ns = _ros_manager.getTimeMillis() * 1000000LL;
        _imu_msg.header.stamp.sec = time_ns / 1000000000LL;
        _imu_msg.header.stamp.nanosec = time_ns % 1000000000LL;
    } else {
        // 使用本地时间
        int64_t time_ns = millis() * 1000000LL;
        _imu_msg.header.stamp.sec = time_ns / 1000000000LL;
        _imu_msg.header.stamp.nanosec = time_ns % 1000000000LL;
    }
    
    // 填充加速度数据 (m/s²)
    _imu_msg.linear_acceleration.x = sensor.getAccelX();
    _imu_msg.linear_acceleration.y = sensor.getAccelY();
    _imu_msg.linear_acceleration.z = sensor.getAccelZ();
    
    // 填充角速度数据 (rad/s)
    _imu_msg.angular_velocity.x = sensor.getGyroX();
    _imu_msg.angular_velocity.y = sensor.getGyroY();
    _imu_msg.angular_velocity.z = sensor.getGyroZ();
}

bool IMUPublisher::publish(const ICM42688Sensor& sensor) {
    if (!_initialized) {
        return false;
    }
    
    // 填充消息数据
    fillMessage(sensor);
    
    // 发布消息
    rcl_ret_t ret = rcl_publish(&_publisher, &_imu_msg, NULL);
    if (ret != RCL_RET_OK) {
        return false;
    }
    
    return true;
}

bool IMUPublisher::setupTimer(uint32_t interval_ms) {
    // 注意: 定时器回调需要在外部定义
    // 这里只创建定时器结构，不添加回调
    // 回调应该在 Main.cpp 中设置
    
    _timer_initialized = true;
    return true;
}
