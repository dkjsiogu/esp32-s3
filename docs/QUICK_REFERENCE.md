# 快速参考指南

## 🚀 快速开始

### 1 分钟快速上手

```bash
# 1. 编译上传
pio run --target upload

# 2. 启动 ROS Agent（新终端）
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200

# 3. 查看数据
ros2 topic echo /imu/data

# 4. 启动 RViz（可选）
rviz2
```

## 📝 常用命令

### PlatformIO

```bash
# 编译
pio run

# 上传
pio run --target upload

# 监视串口
pio device monitor

# 编译+上传+监视
pio run --target upload && pio device monitor

# 清理
pio run --target clean
```

### ROS2

```bash
# 启动 Agent
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200

# 列出话题
ros2 topic list

# 查看 IMU 数据
ros2 topic echo /imu/data

# 查看发布频率
ros2 topic hz /imu/data

# 查看话题信息
ros2 topic info /imu/data

# 查看节点
ros2 node list

# 查看节点信息
ros2 node info /imu_publisher_node
```

### RViz

```bash
# 启动 RViz
rviz2

# 使用配置文件启动
rviz2 -d imu_visualization.rviz
```

## ⚙️ 配置快速修改

### 修改发布频率

在 `include/Config.h`:
```cpp
#define IMU_PUBLISH_INTERVAL_MS 10  // 改为你想要的间隔（毫秒）
// 10ms = 100Hz
// 20ms = 50Hz
// 50ms = 20Hz
```

### 修改话题名称

在 `include/Config.h`:
```cpp
#define IMU_TOPIC_NAME "imu/data"  // 改为你的话题名
```

### 修改 I2C 引脚

在 `include/Config.h`:
```cpp
#define I2C_SDA_PIN 8  // 你的 SDA 引脚
#define I2C_SCL_PIN 9  // 你的 SCL 引脚
```

### 修改传感器量程

在 `include/Config.h`:
```cpp
// 加速度计量程选项: gpm2, gpm4, gpm8, gpm16
#define IMU_ACCEL_RANGE ICM42688::gpm8

// 陀螺仪量程选项: dps250, dps500, dps1000, dps2000
#define IMU_GYRO_RANGE ICM42688::dps500
```

### 修改采样率

在 `include/Config.h`:
```cpp
// ODR 选项: odr1_5625, odr3_125, odr6_25, odr12_5, odr25, 
//          odr50, odr100, odr200, odr500, odr1k, odr2k, odr4k
#define IMU_ACCEL_ODR ICM42688::odr100
#define IMU_GYRO_ODR ICM42688::odr100
```

## 🔧 常见问题快速解决

### IMU 初始化失败

```cpp
// 检查列表:
// 1. I2C 引脚是否正确
// 2. 传感器电源是否稳定（3.3V）
// 3. AD0 引脚是否接 3.3V（地址 0x69）
// 4. 接线是否松动
```

### ROS Agent 连接失败

```bash
# 1. 查找正确的串口设备
ls /dev/tty*

# 2. 检查串口权限
sudo chmod 666 /dev/ttyUSB0

# 3. 添加用户到 dialout 组（永久解决）
sudo usermod -a -G dialout $USER
# 然后注销重新登录

# 4. 尝试不同的设备名
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyACM0 -b 115200
```

### 时间同步失败

```bash
# Agent 端检查
# 确保 Agent 正在运行
ps aux | grep micro_ros_agent

# ESP32 端会自动重试，等待 5-10 秒
# 查看串口输出确认状态
```

### RViz 看不到数据

```bash
# 1. 确认话题存在
ros2 topic list | grep imu

# 2. 确认有数据发布
ros2 topic echo /imu/data --once

# 3. 在 RViz 中设置正确的 Fixed Frame
# Global Options -> Fixed Frame -> "imu_link"

# 4. 添加 IMU 显示
# Add -> By topic -> /imu/data -> Imu
```

## 📊 数据格式速查

### sensor_msgs/Imu 消息结构

```
header:
  stamp:                    # 时间戳
    sec: int32
    nanosec: uint32
  frame_id: "imu_link"      # 坐标系

orientation:                # 方向（四元数，本项目未使用）
  x: 0.0
  y: 0.0
  z: 0.0
  w: 0.0

angular_velocity:           # 角速度 (rad/s)
  x: float64                # 绕 X 轴
  y: float64                # 绕 Y 轴
  z: float64                # 绕 Z 轴

linear_acceleration:        # 线性加速度 (m/s²)
  x: float64                # X 方向
  y: float64                # Y 方向
  z: float64                # Z 方向

# 协方差矩阵（9 个元素，3x3）
orientation_covariance: [-1, 0, 0, 0, 0, 0, 0, 0, 0]  # -1 表示未知
angular_velocity_covariance: [0.01, 0, 0, 0, 0.01, 0, 0, 0, 0.01]
linear_acceleration_covariance: [0.01, 0, 0, 0, 0.01, 0, 0, 0, 0.01]
```

## 🎯 性能参数

### 默认配置

| 参数 | 值 | 说明 |
|------|-----|------|
| 发布频率 | 100 Hz | IMU_PUBLISH_INTERVAL_MS = 10ms |
| 加速度量程 | ±8g | IMU_ACCEL_RANGE |
| 陀螺仪量程 | ±500°/s | IMU_GYRO_RANGE |
| 采样率 | 100 Hz | IMU_ACCEL_ODR / IMU_GYRO_ODR |
| 串口波特率 | 115200 | SERIAL_BAUD_RATE |
| I2C 地址 | 0x69 | IMU_I2C_ADDRESS |

### 推荐配置

| 应用场景 | 发布频率 | 加速度 | 陀螺仪 | 采样率 |
|----------|----------|---------|---------|---------|
| 机器人导航 | 100 Hz | ±8g | ±500°/s | 100 Hz |
| 手持设备 | 50 Hz | ±4g | ±250°/s | 50 Hz |
| 高速运动 | 200 Hz | ±16g | ±2000°/s | 200 Hz |
| 低功耗 | 10 Hz | ±2g | ±250°/s | 12.5 Hz |

## 🐛 调试技巧

### 串口输出分析

```
✓  = 成功
❌ = 错误
⏳ = 等待/进行中

成功启动的输出示例:
========================================
  ESP32-S3 MicroROS IMU Publisher
========================================
初始化 ICM42688 (地址 0x69)...
✓ IMU 初始化成功！
IMU 配置完成
✓ MicroROS 初始化成功！
✓ IMU 发布者初始化成功！
✓ 所有模块初始化完成！
```

### 使用 ROS2 工具调试

```bash
# 记录数据到文件
ros2 bag record /imu/data

# 播放记录的数据
ros2 bag play <bag_file>

# 绘制数据图表
ros2 run rqt_plot rqt_plot /imu/data/linear_acceleration/x:y:z

# 查看 TF 树
ros2 run tf2_tools view_frames
```

### 性能监控

```bash
# 查看 CPU 和内存使用
ros2 topic hz /imu/data --window 100

# 查看消息延迟
ros2 topic delay /imu/data

# 监控带宽
ros2 topic bw /imu/data
```

## 📁 文件速查

```
项目结构:
├── include/Config.h          # 所有配置参数
├── src/Main.cpp              # 主程序入口
├── lib/
│   ├── ICM42688Sensor/       # 传感器类
│   ├── MicroROSManager/      # ROS 管理类
│   └── IMUPublisher/         # 发布者类
├── docs/
│   ├── ARCHITECTURE.md       # 架构文档
│   ├── RVIZ_SETUP.md        # RViz 配置
│   └── QUICK_REFERENCE.md   # 本文档
└── README.md                 # 项目说明
```

## 🔗 有用链接

- [MicroROS 文档](https://micro.ros.org/)
- [sensor_msgs/Imu 定义](http://docs.ros.org/en/api/sensor_msgs/html/msg/Imu.html)
- [ICM42688 数据手册](https://invensense.tdk.com/products/motion-tracking/6-axis/icm-42688-p/)
- [RViz 用户指南](http://wiki.ros.org/rviz/UserGuide)

---

**提示**: 这个文档涵盖了日常使用的 95% 场景。详细信息请查看完整文档。
