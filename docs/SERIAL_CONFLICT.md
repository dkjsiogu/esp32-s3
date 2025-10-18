# MicroROS 串口占用说明

## 重要提示 ⚠️

**MicroROS 使用 Serial 进行通信后，Serial 将不可再用于调试输出！**

## 问题说明

ESP32-S3 通过 USB CDC (`Serial`) 与 MicroROS Agent 通信。当调用 `set_microros_serial_transports(Serial)` 后，Serial 被 MicroROS 完全占用，用于：

1. XRCE-DDS 协议通信
2. 与 ROS2 Agent 的数据交换
3. 话题消息传输

任何后续的 `Serial.print()` 调用都会：
- ❌ 干扰 MicroROS 通信协议
- ❌ 导致数据包损坏
- ❌ 造成连接不稳定
- ❌ 产生乱码输出

## 解决方案

### 当前实现

代码已经调整为：

1. **IMU 初始化阶段** - ✅ 可以使用 Serial 输出
   ```cpp
   Serial.begin(115200);
   imu_sensor.begin();  // 这里的 Serial 输出正常
   imu_sensor.configure();  //这里的 Serial 输出正常
   ```

2. **MicroROS 初始化阶段** - ❌ 禁止使用 Serial 输出
   ```cpp
   ros_manager.begin(Serial, 1);  // Serial 被占用
   // 此后不可再使用 Serial.print()
   ```

3. **运行阶段** - ❌ 禁止使用 Serial 输出
   ```cpp
   void loop() {
       ros_manager.spin();
       // 不要使用 Serial.print()
   }
   ```

### 调试方法

#### 方法 1: 使用 LED 指示器
```cpp
#define LED_PIN 2

void setup() {
    pinMode(LED_PIN, OUTPUT);
    
    // IMU 初始化成功
    if (imu_sensor.begin()) {
        digitalWrite(LED_PIN, HIGH);
        delay(500);
        digitalWrite(LED_PIN, LOW);
    }
    
    // MicroROS 初始化成功
    if (ros_manager.begin(Serial, 1)) {
        // 闪烁 3 次表示成功
        for (int i = 0; i < 3; i++) {
            digitalWrite(LED_PIN, HIGH);
            delay(200);
            digitalWrite(LED_PIN, LOW);
            delay(200);
        }
    }
}
```

#### 方法 2: 使用第二个串口（如果有）
ESP32-S3 有多个 UART，可以使用 Serial1 进行调试：

```cpp
#define DEBUG_RX 44  // 根据你的板子调整
#define DEBUG_TX 43

void setup() {
    // MicroROS 使用 Serial (USB CDC)
    Serial.begin(115200);
    
    // 调试使用 Serial1 (UART)
    Serial1.begin(115200, SERIAL_8N1, DEBUG_RX, DEBUG_TX);
    
    // 调试输出到 Serial1
    Serial1.println("Starting...");
    
    // IMU 初始化
    imu_sensor.begin();
    
    // MicroROS 初始化（占用 Serial）
    ros_manager.begin(Serial, 1);
    
    // 后续调试仍使用 Serial1
    Serial1.println("MicroROS initialized");
}

void loop() {
    ros_manager.spin();
    
    // 使用 Serial1 输出调试信息
    static unsigned long last_debug = 0;
    if (millis() - last_debug > 1000) {
        last_debug = millis();
        Serial1.println("Running...");
    }
}
```

#### 方法 3: 使用 ROS2 话题发布调试信息
```cpp
// 创建一个调试消息发布者
rcl_publisher_t debug_publisher;
std_msgs__msg__String debug_msg;

// 在需要调试时发布消息
debug_msg.data.data = "Debug info";
debug_msg.data.size = strlen("Debug info");
rcl_publish(&debug_publisher, &debug_msg, NULL);

// 在 ROS2 端订阅
// ros2 topic echo /debug
```

#### 方法 4: 条件编译
在 `Config.h` 中添加调试开关：

```cpp
#define ENABLE_DEBUG_OUTPUT 0  // 生产环境设为 0

#if ENABLE_DEBUG_OUTPUT
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
#endif
```

## 观察运行状态

### 通过 ROS2 工具监控

```bash
# 查看节点是否在线
ros2 node list

# 查看话题
ros2 topic list

# 查看话题数据
ros2 topic echo /imu/data

# 查看发布频率
ros2 topic hz /imu/data

# 查看节点信息
ros2 node info /imu_publisher_node
```

### 通过 MicroROS Agent 日志

启动 Agent 时添加详细日志：
```bash
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200 -v6
```

观察日志输出，应该能看到：
- 客户端连接
- 话题创建
- 发布者创建
- 数据传输

## 常见问题

### Q: 为什么看不到任何串口输出？
A: 正常！MicroROS 占用了 Serial，不会有调试输出。使用 ROS2 工具监控状态。

### Q: 如何确认系统在运行？
A: 使用 `ros2 topic hz /imu/data` 查看是否在以 100Hz 发布数据。

### Q: 如何调试错误？
A: 
1. 使用 LED 指示器
2. 使用第二个串口
3. 使用 ROS2 话题
4. 查看 MicroROS Agent 日志

### Q: 可以临时启用串口调试吗？
A: 可以，但需要在 `ros_manager.begin()` 之前完成所有调试，或者使用 Serial1。

## 最佳实践

1. ✅ **IMU 初始化前**：使用 Serial 输出确认硬件正常
2. ✅ **MicroROS 初始化后**：完全停止使用 Serial
3. ✅ **运行时监控**：使用 ROS2 工具而非 Serial
4. ✅ **错误指示**：使用 LED 而非 Serial
5. ✅ **生产环境**：移除所有 Serial 调试代码

## 代码示例

### 正确的初始化顺序

```cpp
void setup() {
    // 阶段 1: Serial 调试可用
    Serial.begin(115200);
    delay(2000);
    
    // 阶段 2: IMU 初始化（可以使用 Serial）
    if (!imu_sensor.begin()) {
        // ✅ 此时可以使用 Serial
        Serial.println("IMU init failed!");
        while(1) { delay(100); }
    }
    Serial.println("IMU OK");  // ✅ 可以
    
    // 阶段 3: MicroROS 初始化（Serial 即将被占用）
    if (!ros_manager.begin(Serial, 1)) {
        // ❌ Serial 已被占用，这里的输出会干扰通信
        while(1) { delay(100); }  // 只能死循环或 LED 指示
    }
    
    // 阶段 4: 后续初始化（Serial 不可用）
    imu_publisher.begin();  // ❌ 内部不应有 Serial 输出
    
    // ❌ 禁止在这里使用 Serial.print()
}

void loop() {
    ros_manager.spin();
    // ❌ 禁止使用 Serial.print()
}
```

---

**记住**: Serial 要么用于调试，要么用于 MicroROS，不能同时使用！
