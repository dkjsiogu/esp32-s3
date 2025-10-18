# ESP32-S3 MicroROS IMU Publisher

一个模块化、可扩展的 ESP32-S3 项目，用于将 ICM42688 IMU 传感器数据发布到 ROS2。

## 📋 项目特性

- ✅ **模块化设计**: 清晰的类层次结构，高内聚低耦合
- ✅ **易于扩展**: 支持轻松添加新的传感器和发布者
- ✅ **ROS2 集成**: 通过 MicroROS 与 ROS2 无缝通信
- ✅ **时间同步**: 支持与 ROS2 的时间同步
- ✅ **RViz 可视化**: 可在 RViz 中实时查看 IMU 数据

## 🏗️ 项目架构

```
esp32-s3/
├── include/
│   └── Config.h              # 统一配置文件
├── lib/
│   ├── ICM42688Sensor/       # IMU 传感器封装
│   │   ├── ICM42688Sensor.h
│   │   └── ICM42688Sensor.cpp
│   ├── MicroROSManager/      # MicroROS 管理器
│   │   ├── MicroROSManager.h
│   │   └── MicroROSManager.cpp
│   └── IMUPublisher/         # IMU 数据发布者
│       ├── IMUPublisher.h
│       └── IMUPublisher.cpp
├── src/
│   └── Main.cpp              # 主程序（简洁清晰）
└── platformio.ini            # PlatformIO 配置
```

## 📦 模块说明

### 1. ICM42688Sensor 类
**职责**: 传感器硬件抽象层
- 初始化 I2C 通信
- 配置传感器参数（量程、采样率）
- 读取并转换传感器数据
- 提供标准单位数据接口（m/s², rad/s）

### 2. MicroROSManager 类
**职责**: ROS 节点和通信管理
- 初始化 MicroROS 环境
- 管理 ROS 节点生命周期
- 处理时间同步
- 管理执行器（回调处理）

### 3. IMUPublisher 类
**职责**: IMU 数据发布
- 创建 ROS2 发布者
- 格式化 sensor_msgs/Imu 消息
- 添加时间戳和坐标系信息
- 发布数据到 ROS2 话题

### 4. Config.h
**职责**: 统一配置管理
- I2C 引脚配置
- IMU 传感器参数
- ROS 话题和节点配置
- 定时器间隔设置

## 🔧 硬件连接

```
ESP32-S3      ICM42688
---------     ---------
GPIO 8    --> SDA
GPIO 9    --> SCL
3.3V      --> VCC
GND       --> GND
3.3V      --> AD0 (设置地址为 0x69)
```

## 🚀 使用方法

### 1. 编译和上传

```bash
# 编译项目
pio run

# 上传到设备
pio run --target upload

# 打开串口监视器
pio device monitor
```

### 2. 启动 MicroROS Agent

在 ROS2 工作空间中运行：

```bash
# 方法1: 使用 USB 串口
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200

# 方法2: 查找设备
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyACM0 -b 115200
```

### 3. 查看话题

```bash
# 列出所有话题
ros2 topic list

# 查看 IMU 数据
ros2 topic echo /imu/data

# 查看话题信息
ros2 topic info /imu/data
```

### 4. RViz 可视化

```bash
# 启动 RViz
rviz2

# 在 RViz 中:
# 1. Add -> By topic -> /imu/data -> Imu
# 2. 设置 Fixed Frame 为 "imu_link"
# 3. 调整 Imu 显示参数
```

## ⚙️ 配置说明

所有配置集中在 `include/Config.h` 中：

```cpp
// 修改 I2C 引脚
#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

// 修改发布频率 (Hz)
#define IMU_PUBLISH_INTERVAL_MS 10  // 100Hz

// 修改话题名称
#define IMU_TOPIC_NAME "imu/data"

// 修改传感器参数
#define IMU_ACCEL_RANGE ICM42688::gpm8   // ±8g
#define IMU_GYRO_RANGE ICM42688::dps500  // ±500°/s
```

## 📊 数据格式

发布的 IMU 数据遵循 ROS2 标准 `sensor_msgs/Imu` 格式：

```
header:
  stamp: {sec: xxx, nanosec: xxx}
  frame_id: "imu_link"
orientation: {x: 0, y: 0, z: 0, w: 0}  # 未使用
angular_velocity: {x: rad/s, y: rad/s, z: rad/s}
linear_acceleration: {x: m/s², y: m/s², z: m/s²}
orientation_covariance: [-1, ...]       # 未知
angular_velocity_covariance: [0.01, ...]
linear_acceleration_covariance: [0.01, ...]
```

## 🔍 故障排除

### 问题: IMU 初始化失败
- 检查 I2C 连接
- 确认 AD0 引脚连接到 3.3V（地址 0x69）
- 检查电源是否稳定

### 问题: 无法连接到 MicroROS Agent
- 确认串口设备路径正确
- 检查波特率设置（115200）
- 尝试重启 Agent 和 ESP32

### 问题: 时间同步失败
- 确保 MicroROS Agent 正在运行
- 检查网络/串口连接
- 系统会自动重试，等待几秒

## 📈 扩展示例

### 添加新的发布者

1. 在 `lib/` 下创建新的类
2. 在 `Main.cpp` 中实例化
3. 在 `setup()` 中初始化
4. 在回调或 `loop()` 中调用

```cpp
// lib/TemperaturePublisher/TemperaturePublisher.h
class TemperaturePublisher {
    // 实现...
};

// Main.cpp
TemperaturePublisher temp_pub(ros_manager, "temperature");
temp_pub.begin();
```

## 📝 许可证

本项目采用 MIT 许可证。

## 🤝 贡献

欢迎提交 Issue 和 Pull Request！

---

**作者**: AI Architecture Assistant  
**日期**: 2025-10-18  
**版本**: 1.0.0
