#include <Arduino.h>
#include <micro_ros_platformio.h>
#include "ICM42688.h"
#include <Wire.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>

#include <std_msgs/msg/string.h>

#include <TimeLib.h>

rclc_executor_t executor;
rclc_support_t support;
rcl_allocator_t allocator;
rcl_node_t node;
rcl_timer_t timer;

// 添加发布者
rcl_publisher_t time_publisher;
std_msgs__msg__String time_msg;

const int timeout_ms = 1000;
static int64_t time_ms;
static time_t time_seconds;

// 为消息数据分配持久内存
char time_msg_data[50];

// 定时器回调函数
void timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
  (void)last_call_time;
  if (timer != NULL)
  {
    // 发布当前时间到 ROS 2 话题
    if (rmw_uros_epoch_synchronized()) {
      time_ms = rmw_uros_epoch_millis();
      time_seconds = time_ms / 1000;
      setTime(time_seconds + 8 * 3600); // 转换为北京时间
      
      // 格式化时间字符串到持久内存
      snprintf(time_msg_data, sizeof(time_msg_data), "%04d-%02d-%02d %02d:%02d:%02d", 
               year(), month(), day(), hour(), minute(), second());
      
      // 设置要发布的消息
      time_msg.data.data = time_msg_data;
      time_msg.data.size = strlen(time_msg_data);
      
      // 发布消息
      rcl_ret_t ret = rcl_publish(&time_publisher, &time_msg, NULL);
      if (ret != RCL_RET_OK) {
        Serial.print("Failed to publish time message, error code: ");
        Serial.println(ret);
      } else {
        Serial.print("Published to ROS: ");
        Serial.println(time_msg_data);
      }
    } else {
      Serial.println("Time not synchronized, skipping publish");
    }
  }
}

void setup()
{
  Serial.begin(115200);
  
  // 设置通过串口进行MicroROS通信
  set_microros_serial_transports(Serial);
  delay(2000);
  
  Serial.println("Starting MicroROS Time Sync Node...");
  
  // 初始化内存分配器
  allocator = rcl_get_default_allocator();
  
  // 创建初始化选项
  rclc_support_init(&support, 0, NULL, &allocator);
  
  // 创建节点
  rclc_node_init_default(&node, "example15_time_sync", "", &support);
  
  // 创建发布者
  rcl_ret_t ret = rclc_publisher_init_default(
    &time_publisher, 
    &node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
    "microros_time");
  
  if (ret != RCL_RET_OK) {
    Serial.print("Failed to create publisher, error code: ");
    Serial.println(ret);
    while(1) { delay(100); }
  }
  
  // 创建定时器（1000ms间隔，每秒发布一次）
  ret = rclc_timer_init_default(&timer, &support, RCL_MS_TO_NS(1000), timer_callback);
  if (ret != RCL_RET_OK) {
    Serial.print("Failed to create timer, error code: ");
    Serial.println(ret);
    while(1) { delay(100); }
  }
  
  // 创建执行器并添加定时器
  rclc_executor_init(&executor, &support.context, 1, &allocator);
  rclc_executor_add_timer(&executor, &timer);

  // 初始化消息
  time_msg.data.data = time_msg_data;
  time_msg.data.capacity = sizeof(time_msg_data);
  time_msg.data.size = 0;

  Serial.println("MicroROS Node Started with Publisher!");
  Serial.println("Topic: /microros_time");
  Serial.println("Waiting for time synchronization...");
}

void loop()
{
  // 关键：必须定期运行执行器来处理消息
  rclc_executor_spin_some(&executor, RCL_MS_TO_NS(100));
  
  // 同步时间
  static unsigned long last_sync_attempt = 0;
  if (!rmw_uros_epoch_synchronized())
  {
    if (millis() - last_sync_attempt > 5000) {
      last_sync_attempt = millis();
      Serial.println("Attempting time synchronization...");
      rmw_uros_sync_session(timeout_ms);
      if (rmw_uros_epoch_synchronized())
      {
        time_ms = rmw_uros_epoch_millis();
        time_seconds = time_ms / 1000;
        setTime(time_seconds + 8 * 3600); // 转换为北京时间
        
        Serial.println("Time synchronized successfully!");
        
        char time_buf[25];
        snprintf(time_buf, sizeof(time_buf), "%04d-%02d-%02d %02d:%02d:%02d", 
                 year(), month(), day(), hour(), minute(), second());
        Serial.print("Current time: ");
        Serial.println(time_buf);
      }
      else
      {
        Serial.println("Time synchronization failed, will retry...");
      }
    }
  }
  else
  {
    // 仅显示当前时间（不在回调中重复显示）
    static unsigned long last_display = 0;
    if (millis() - last_display > 5000) { // 每5秒显示一次
      last_display = millis();
      char time_buf[25];
      snprintf(time_buf, sizeof(time_buf), "%04d-%02d-%02d %02d:%02d:%02d", 
               year(), month(), day(), hour(), minute(), second());
      Serial.print("Synchronized time: ");
      Serial.println(time_buf);
    }
  }
  
  delay(10);
}