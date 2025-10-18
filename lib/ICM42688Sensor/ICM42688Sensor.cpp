#include "ICM42688Sensor.h"

#define GRAVITY 9.80665f
#define DEG_TO_RAD 0.017453292519943295f

ICM42688Sensor::ICM42688Sensor(TwoWire& wire, uint8_t address, int sda_pin, int scl_pin)
    : _imu(wire, address)
    , _wire(wire)
    , _address(address)
    , _sda_pin(sda_pin)
    , _scl_pin(scl_pin)
    , _initialized(false)
    , _accel_x(0), _accel_y(0), _accel_z(0)
    , _gyro_x(0), _gyro_y(0), _gyro_z(0)
    , _temperature(0)
{
}

bool ICM42688Sensor::begin() {
    // 初始化 I2C 总线
    _wire.begin(_sda_pin, _scl_pin);
    
    Serial.print("初始化 ICM42688 (地址 0x");
    Serial.print(_address, HEX);
    Serial.println(")...");
    
    // 启动与 IMU 的通信
    int status = _imu.begin();
    if (status < 0) {
        Serial.println("❌ IMU 初始化失败");
        Serial.print("状态代码: ");
        Serial.println(status);
        _initialized = false;
        return false;
    }
    
    Serial.println("✓ IMU 初始化成功！");
    _initialized = true;
    return true;
}

void ICM42688Sensor::configure(ICM42688::AccelFS accel_fs, 
                                ICM42688::GyroFS gyro_fs,
                                ICM42688::ODR accel_odr, 
                                ICM42688::ODR gyro_odr) {
    if (!_initialized) {
        Serial.println("警告: IMU 未初始化，无法配置");
        return;
    }

    _imu.setAccelFS(accel_fs);
    _imu.setGyroFS(gyro_fs);
    _imu.setAccelODR(accel_odr);
    _imu.setGyroODR(gyro_odr);

    Serial.println("IMU 配置完成:");
    Serial.println("  - 加速度计量程已设置");
    Serial.println("  - 陀螺仪量程已设置");
    Serial.println("  - 输出速率已设置");
}

void ICM42688Sensor::update() {
    if (!_initialized) {
        return;
    }

    // 从传感器读取最新数据
    _imu.getAGT();
    
    // 更新缓存数据并转换单位
    // 加速度: g -> m/s²
    _accel_x = _imu.accX() * GRAVITY;
    _accel_y = _imu.accY() * GRAVITY;
    _accel_z = _imu.accZ() * GRAVITY;
    
    // 角速度: deg/s -> rad/s
    _gyro_x = _imu.gyrX() * DEG_TO_RAD;
    _gyro_y = _imu.gyrY() * DEG_TO_RAD;
    _gyro_z = _imu.gyrZ() * DEG_TO_RAD;
    
    // 温度
    _temperature = _imu.temp();
}
