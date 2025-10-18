# 常见问题排查指南

## 问题 1: 话题存在但收不到数据

### 症状
```bash
ros2 topic list      # ✅ 能看到 /imu/data
ros2 topic info /imu/data  # ✅ 显示有 1 个发布者
ros2 topic echo /imu/data  # ❌ 收不到任何数据
```

### 原因
定时器对象 `imu_timer` 是 `setup()` 函数中的**局部变量**，在函数结束后被销毁，导致定时器失效。

### 错误代码示例
```cpp
void setup() {
    // ... 其他初始化 ...
    
    // ❌ 错误：局部变量
    rcl_timer_t imu_timer;
    rclc_timer_init_default(&imu_timer, ...);
    rclc_executor_add_timer(ros_manager.getExecutor(), &imu_timer);
    
    // setup() 结束后，imu_timer 被销毁！
}
```

### 正确代码
```cpp
// ✅ 正确：全局变量
rcl_timer_t imu_timer;

void setup() {
    // ... 其他初始化 ...
    
    // 使用全局变量
    rclc_timer_init_default(&imu_timer, ...);
    rclc_executor_add_timer(ros_manager.getExecutor(), &imu_timer);
    
    // setup() 结束后，imu_timer 仍然有效
}
```

### 解决方案
将 `imu_timer` 声明为**全局变量**：

```cpp
// 在文件顶部，与其他全局对象一起
ICM42688Sensor imu_sensor(...);
MicroROSManager ros_manager(...);
IMUPublisher imu_publisher(...);
rcl_timer_t imu_timer;  // ✅ 全局变量
```

## 问题 2: 时间同步失败

### 症状
```
⏳ 等待时间同步...
⏳ 时间同步失败，将重试...
```

### 可能原因
1. MicroROS Agent 未运行
2. 串口连接问题
3. 通信延迟

### 解决方案

#### 1. 确认 Agent 正在运行
```bash
ps aux | grep micro_ros_agent
```

#### 2. 重启 Agent
```bash
# Ctrl+C 停止当前 Agent
# 重新启动
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200
```

#### 3. 检查串口设备
```bash
ls -l /dev/ttyUSB* /dev/ttyACM*
```

#### 4. 增加同步超时时间
在 `Config.h` 中：
```cpp
#define TIME_SYNC_TIMEOUT_MS 2000  // 增加到 2 秒
```

## 问题 3: IMU 初始化失败

### 症状
```
❌ IMU 传感器初始化失败！
状态代码: -1
```

### 检查列表

#### 1. 硬件连接
```
ESP32-S3    ICM42688
--------    --------
GPIO 8  --> SDA
GPIO 9  --> SCL
3.3V    --> VCC
GND     --> GND
3.3V    --> AD0  (设置地址为 0x69)
```

#### 2. I2C 地址
确认 AD0 引脚连接：
- AD0 → GND: 地址 = 0x68
- AD0 → 3.3V: 地址 = 0x69

在 `Config.h` 中修改：
```cpp
#define IMU_I2C_ADDRESS 0x68  // 或 0x69
```

#### 3. I2C 扫描
添加 I2C 扫描代码到 `setup()` 前：
```cpp
void scanI2C() {
    Serial.println("Scanning I2C...");
    for (byte addr = 1; addr < 127; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            Serial.print("Found device at 0x");
            Serial.println(addr, HEX);
        }
    }
}
```

#### 4. 检查电源
- 确保 3.3V 电源稳定
- 测量电压是否在 3.0V - 3.6V 范围内
- 添加退耦电容（0.1μF）

## 问题 4: 编译错误 - 模板相关

### 症状
```
error: no matching function for call to 'MicroROSManager::begin(HWCDC&, int)'
```

### 原因
ESP32-S3 使用 HWCDC (USB CDC) 而不是 HardwareSerial

### 解决方案
确保 `MicroROSManager.h` 中使用模板：
```cpp
template<typename SerialType>
bool begin(SerialType& serial_port, size_t max_timers = 2);
```

并且实现在头文件中（不是 .cpp 文件）

## 问题 5: 发布频率不正确

### 检查当前频率
```bash
ros2 topic hz /imu/data
```

### 调整频率
在 `Config.h` 中：
```cpp
#define IMU_PUBLISH_INTERVAL_MS 10  // 10ms = 100Hz
// 修改为你想要的频率
// 20ms = 50Hz
// 50ms = 20Hz
// 100ms = 10Hz
```

## 问题 6: RViz 看不到 IMU 数据

### 检查列表

#### 1. Fixed Frame 设置
确保设置为 `imu_link`（不是 `map` 或 `base_link`）

#### 2. 添加 IMU 显示
- Add → By topic → /imu/data → Imu

#### 3. 调整显示参数
```
Acceleration Axes Length: 1.0
Angular Velocity Axes Length: 0.5
Box Size: 0.3
```

#### 4. 确认数据在发布
```bash
ros2 topic echo /imu/data --once
```

## 调试技巧

### 1. 串口监视器
使用 PlatformIO 监视器查看调试输出：
```bash
pio device monitor
```

### 2. 增加调试信息
在回调函数中添加：
```cpp
void imu_timer_callback(...) {
    Serial.println("Timer callback triggered!");  // 调试输出
    imu_sensor.update();
    imu_publisher.publish(imu_sensor);
}
```

### 3. 检查发布状态
修改 `IMUPublisher::publish()` 返回值检查：
```cpp
if (!imu_publisher.publish(imu_sensor)) {
    Serial.println("Publish failed!");
}
```

### 4. 监控 ROS Agent 日志
启动 Agent 时添加详细日志：
```bash
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200 -v6
```

## 性能优化

### 1. 减少调试输出
在生产环境中，注释掉调试 `Serial.print` 语句

### 2. 优化发布频率
根据应用需求选择合适的频率（不是越高越好）

### 3. 检查内存使用
```cpp
void loop() {
    static unsigned long last_check = 0;
    if (millis() - last_check > 10000) {
        last_check = millis();
        Serial.printf("Free heap: %d bytes\n", ESP.getFreeHeap());
    }
}
```

## 获取帮助

### 有用的命令
```bash
# 查看所有 ROS 话题
ros2 topic list -v

# 查看节点信息
ros2 node list
ros2 node info /imu_publisher_node

# 检查话题类型
ros2 interface show sensor_msgs/msg/Imu

# 记录数据用于分析
ros2 bag record /imu/data
```

### 相关文档
- [MicroROS 故障排除](https://micro.ros.org/docs/tutorials/core/troubleshooting/)
- [ROS2 话题调试](https://docs.ros.org/en/humble/Tutorials/Topics/Understanding-ROS2-Topics.html)
- [PlatformIO 调试](https://docs.platformio.org/en/latest/plus/debugging.html)

---

**提示**: 大多数问题都可以通过查看串口输出和 ROS Agent 日志来定位。
