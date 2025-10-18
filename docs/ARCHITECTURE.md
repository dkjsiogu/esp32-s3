# 项目架构说明

## 🎯 设计原则

本项目遵循以下软件工程原则：

1. **单一职责原则 (SRP)**: 每个类只负责一个功能模块
2. **开闭原则 (OCP)**: 对扩展开放，对修改封闭
3. **依赖倒置原则 (DIP)**: 依赖抽象而非具体实现
4. **高内聚低耦合**: 模块内部紧密相关，模块之间松散耦合

## 📦 模块详细设计

### 1. ICM42688Sensor - 传感器抽象层

**设计目标**: 
- 隔离硬件细节
- 提供标准化的数据接口
- 便于单元测试和硬件替换

**核心方法**:
```cpp
bool begin()                    // 初始化传感器
void configure(...)             // 配置传感器参数
void update()                   // 更新传感器数据
float getAccelX/Y/Z()          // 获取加速度 (m/s²)
float getGyroX/Y/Z()           // 获取角速度 (rad/s)
float getTemperature()         // 获取温度 (°C)
```

**优点**:
- ✅ 屏蔽 I2C 通信细节
- ✅ 自动单位转换（g→m/s², deg/s→rad/s）
- ✅ 数据缓存机制，减少重复读取
- ✅ 易于 mock 测试

### 2. MicroROSManager - ROS 通信管理

**设计目标**:
- 统一管理 ROS 生命周期
- 处理时间同步逻辑
- 提供执行器接口

**核心方法**:
```cpp
bool begin(Serial, max_timers) // 初始化 MicroROS
void spin(timeout)             // 执行回调
void syncTime(...)             // 时间同步
bool isTimeSynchronized()      // 检查同步状态
String getFormattedTime()      // 获取格式化时间
```

**优点**:
- ✅ 封装复杂的 ROS 初始化流程
- ✅ 自动重试时间同步
- ✅ 统一的错误处理
- ✅ 支持多个发布者/订阅者

### 3. IMUPublisher - IMU 数据发布者

**设计目标**:
- 专注于 IMU 数据格式化和发布
- 符合 ROS2 sensor_msgs/Imu 标准
- 支持自定义话题和坐标系

**核心方法**:
```cpp
bool begin()                   // 初始化发布者
bool publish(sensor)           // 发布 IMU 数据
```

**优点**:
- ✅ 自动填充时间戳
- ✅ 正确设置协方差矩阵
- ✅ 遵循 ROS2 消息规范
- ✅ 易于扩展其他消息类型

### 4. Config.h - 配置中心

**设计目标**:
- 集中管理所有配置参数
- 便于快速调整和移植
- 避免魔法数字

**配置类别**:
- I2C 硬件配置
- IMU 传感器参数
- ROS 话题和节点信息
- 定时器和时间同步参数

**优点**:
- ✅ 一处修改，全局生效
- ✅ 清晰的参数说明
- ✅ 便于不同环境切换
- ✅ 编译时常量优化

## 🔄 数据流程

```
┌─────────────┐
│ ICM42688    │
│ Hardware    │
└──────┬──────┘
       │ I2C
       ▼
┌─────────────────┐
│ ICM42688Sensor  │  ◄── 硬件抽象层
│ - begin()       │
│ - update()      │
│ - getAccel*()   │
│ - getGyro*()    │
└────────┬────────┘
         │ 标准数据接口
         ▼
┌─────────────────┐
│ Timer Callback  │  ◄── 定时触发
│ - update sensor │
│ - publish data  │
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│ IMUPublisher    │  ◄── 数据发布层
│ - fillMessage() │
│ - publish()     │
└────────┬────────┘
         │ ROS2 消息
         ▼
┌─────────────────┐
│MicroROSManager  │  ◄── ROS 通信层
│ - spin()        │
│ - syncTime()    │
└────────┬────────┘
         │ Serial
         ▼
┌─────────────────┐
│ ROS2 Agent      │  ◄── ROS2 系统
│ - /imu/data     │
└─────────────────┘
```

## 🧩 扩展指南

### 添加新传感器

1. 创建传感器类 `lib/NewSensor/NewSensor.{h,cpp}`
   ```cpp
   class NewSensor {
   public:
       bool begin();
       void update();
       float getData();
   };
   ```

2. 在 `Main.cpp` 中实例化
   ```cpp
   NewSensor new_sensor(...);
   ```

3. 在 `setup()` 中初始化
   ```cpp
   new_sensor.begin();
   new_sensor.configure();
   ```

### 添加新发布者

1. 创建发布者类 `lib/NewPublisher/NewPublisher.{h,cpp}`
   ```cpp
   class NewPublisher {
   public:
       NewPublisher(MicroROSManager& ros_mgr, ...);
       bool begin();
       bool publish(const NewSensor& sensor);
   };
   ```

2. 在 `Main.cpp` 中使用
   ```cpp
   NewPublisher new_pub(ros_manager, ...);
   new_pub.begin();
   ```

3. 创建定时器或在 loop 中调用
   ```cpp
   new_pub.publish(new_sensor);
   ```

### 添加订阅者

1. 创建订阅者类继承发布者模式
2. 实现回调函数
3. 添加到执行器

```cpp
void subscription_callback(const void* msgin) {
    const std_msgs__msg__String* msg = (const std_msgs__msg__String*)msgin;
    // 处理接收到的消息
}
```

## 📊 内存管理

### 静态分配策略
- ✅ 所有对象在编译时确定大小
- ✅ 避免动态内存分配（防止碎片）
- ✅ 适合嵌入式系统

### 对象生命周期
```cpp
// 全局对象（整个程序运行期间存在）
ICM42688Sensor imu_sensor(...);      // 自动初始化
MicroROSManager ros_manager(...);    // 自动初始化
IMUPublisher imu_publisher(...);     // 自动初始化

// setup() 中配置
imu_sensor.begin();
ros_manager.begin();
imu_publisher.begin();

// loop() 中使用
imu_sensor.update();
imu_publisher.publish(imu_sensor);
```

## 🔍 调试技巧

### 模块化调试
每个模块都有独立的初始化状态和错误报告：

```cpp
if (!imu_sensor.begin()) {
    // 专注于 I2C 和传感器硬件问题
}

if (!ros_manager.begin()) {
    // 专注于 ROS 连接和配置问题
}

if (!imu_publisher.begin()) {
    // 专注于发布者创建问题
}
```

### 串口输出分级
- `✓` 成功信息
- `❌` 错误信息
- `⏳` 等待/进行中
- 包含详细的错误代码

### 性能监控
```cpp
// 在回调中添加计时
unsigned long start = micros();
imu_sensor.update();
unsigned long duration = micros() - start;
Serial.printf("Update time: %lu us\n", duration);
```

## 🎓 最佳实践

### 1. 配置优先级
所有可配置参数都放在 `Config.h` 中

### 2. 错误处理
每个模块都返回明确的成功/失败状态

### 3. 日志输出
使用统一的格式和符号（✓ ❌ ⏳）

### 4. 单元职责
每个类只做一件事，并做好

### 5. 接口抽象
通过接口而非实现编程

## 📝 代码风格

### 命名约定
- 类名: `PascalCase` (如 `IMUPublisher`)
- 函数名: `camelCase` (如 `getAccelX`)
- 成员变量: `_snake_case` (如 `_imu_msg`)
- 常量: `UPPER_CASE` (如 `GRAVITY`)

### 注释规范
- 文件头: 说明模块功能和职责
- 函数: Doxygen 格式文档
- 复杂逻辑: 内联注释说明

### 代码组织
```cpp
// 头文件顺序
#include <系统库>
#include "本地库"
#include "Config.h"

// 类定义顺序
public:
    构造/析构
    核心功能
    辅助功能
    getter/setter
private:
    成员变量
    私有方法
```

## 🚀 性能考虑

### 1. 避免阻塞
- 使用定时器而非 delay
- 异步处理长时间操作

### 2. 减少内存拷贝
- 使用引用传递
- 缓存传感器数据

### 3. 优化循环
- 避免 loop() 中频繁的重复计算
- 使用静态变量缓存状态

## 🔐 安全考虑

### 1. 初始化检查
每个操作都检查模块是否已初始化

### 2. 边界检查
数组访问和缓冲区操作都进行边界检查

### 3. 超时处理
所有等待操作都有超时机制

---

**架构版本**: 1.0.0  
**最后更新**: 2025-10-18
