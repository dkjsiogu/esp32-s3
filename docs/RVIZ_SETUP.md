# RViz 配置说明

## 快速启动 RViz

1. 确保 MicroROS Agent 正在运行
2. 启动 RViz:
   ```bash
   rviz2
   ```

## 手动配置步骤

### 1. 设置 Fixed Frame
- 在左侧 "Global Options" 中
- 设置 "Fixed Frame" 为: `imu_link`

### 2. 添加 IMU 显示
- 点击左下角 "Add" 按钮
- 选择 "By topic"
- 展开 `/imu/data`
- 选择 "Imu"
- 点击 "OK"

### 3. 调整 IMU 显示参数
在左侧 "Imu" 显示项中可以调整:
- **Acceleration Arrow Scale**: 加速度箭头缩放
- **Acceleration Arrow Color**: 加速度箭头颜色
- **Angular Velocity Arrow Scale**: 角速度箭头缩放
- **Box Scale**: 盒子大小

### 4. 保存配置
- File -> Save Config As
- 保存为 `imu_visualization.rviz`

## 或者使用预配置文件

将下面的内容保存为 `imu_visualization.rviz`:

```yaml
Panels:
  - Class: rviz_common/Displays
    Name: Displays
  - Class: rviz_common/Time
    Name: Time

Visualization Manager:
  Global Options:
    Fixed Frame: imu_link
    Frame Rate: 30

  Displays:
    - Class: rviz_default_plugins/Imu
      Enabled: true
      Name: IMU
      Topic:
        Value: /imu/data
      Acceleration Axes Length: 1.0
      Acceleration Axes Radius: 0.1
      Angular Velocity Axes Length: 0.5
      Angular Velocity Axes Radius: 0.05
      Box Size: 0.3
```

然后启动:
```bash
rviz2 -d imu_visualization.rviz
```

## 验证数据

### 查看原始数据
```bash
ros2 topic echo /imu/data
```

### 查看发布频率
```bash
ros2 topic hz /imu/data
```

### 检查消息类型
```bash
ros2 topic info /imu/data
```

预期输出:
```
Type: sensor_msgs/msg/Imu
Publisher count: 1
Subscription count: 1
```

## 调试技巧

### 如果看不到数据:
1. 确认话题存在: `ros2 topic list`
2. 检查消息是否发布: `ros2 topic echo /imu/data`
3. 检查 Fixed Frame 是否正确
4. 检查 ESP32 串口输出

### 如果箭头太小/太大:
- 调整 "Acceleration Axes Length"
- 调整 "Angular Velocity Axes Length"
- 调整 "Box Size"

### 如果想同时显示多个传感器:
- 为每个传感器使用不同的 frame_id
- 在 RViz 中添加多个 Imu 显示
- 使用 TF 树管理坐标系关系
