#ifndef ICM42688_SENSOR_H
#define ICM42688_SENSOR_H

#include <Arduino.h>
#include <Wire.h>
#include "ICM42688.h"

/**
 * @brief ICM42688 传感器封装类
 * 
 * 提供简洁的接口用于初始化和读取 ICM42688 IMU 传感器数据
 */
class ICM42688Sensor {
public:
    /**
     * @brief 构造函数
     * @param wire I2C 接口引用
     * @param address I2C 地址
     * @param sda_pin SDA 引脚
     * @param scl_pin SCL 引脚
     */
    ICM42688Sensor(TwoWire& wire, uint8_t address, int sda_pin, int scl_pin);

    /**
     * @brief 初始化传感器
     * @return true 初始化成功, false 初始化失败
     */
    bool begin();

    /**
     * @brief 配置传感器参数
     * @param accel_fs 加速度计量程
     * @param gyro_fs 陀螺仪量程
     * @param accel_odr 加速度计输出速率
     * @param gyro_odr 陀螺仪输出速率
     */
    void configure(ICM42688::AccelFS accel_fs, 
                   ICM42688::GyroFS gyro_fs,
                   ICM42688::ODR accel_odr, 
                   ICM42688::ODR gyro_odr);

    /**
     * @brief 更新传感器数据（从硬件读取最新值）
     */
    void update();

    /**
     * @brief 获取加速度 X 轴数据 (m/s²)
     */
    float getAccelX() const { return _accel_x; }

    /**
     * @brief 获取加速度 Y 轴数据 (m/s²)
     */
    float getAccelY() const { return _accel_y; }

    /**
     * @brief 获取加速度 Z 轴数据 (m/s²)
     */
    float getAccelZ() const { return _accel_z; }

    /**
     * @brief 获取角速度 X 轴数据 (rad/s)
     */
    float getGyroX() const { return _gyro_x; }

    /**
     * @brief 获取角速度 Y 轴数据 (rad/s)
     */
    float getGyroY() const { return _gyro_y; }

    /**
     * @brief 获取角速度 Z 轴数据 (rad/s)
     */
    float getGyroZ() const { return _gyro_z; }

    /**
     * @brief 获取温度数据 (°C)
     */
    float getTemperature() const { return _temperature; }

    /**
     * @brief 检查传感器是否已初始化
     */
    bool isInitialized() const { return _initialized; }

private:
    ICM42688 _imu;
    TwoWire& _wire;
    uint8_t _address;
    int _sda_pin;
    int _scl_pin;
    bool _initialized;

    // 传感器数据缓存
    float _accel_x, _accel_y, _accel_z;
    float _gyro_x, _gyro_y, _gyro_z;
    float _temperature;
};

#endif // ICM42688_SENSOR_H
