#include "MicroROSManager.h"

MicroROSManager::MicroROSManager(const char* node_name, const char* node_namespace)
    : _node_name(node_name)
    , _node_namespace(node_namespace)
    , _initialized(false)
    , _last_sync_attempt(0)
    , _timezone_offset_hours(0)
{
}

MicroROSManager::~MicroROSManager() {
    // 清理资源
    if (_initialized) {
        rcl_node_fini(&_node);
    }
}

void MicroROSManager::spin(uint64_t timeout_ns) {
    if (_initialized) {
        rclc_executor_spin_some(&_executor, timeout_ns);
    }
}

void MicroROSManager::syncTime(int timeout_ms, unsigned long retry_interval_ms, int timezone_offset_hours) {
    _timezone_offset_hours = timezone_offset_hours;
    
    if (!rmw_uros_epoch_synchronized()) {
        if (millis() - _last_sync_attempt > retry_interval_ms) {
            _last_sync_attempt = millis();
            
            rmw_uros_sync_session(timeout_ms);
            
            if (rmw_uros_epoch_synchronized()) {
                int64_t time_ms = rmw_uros_epoch_millis();
                time_t time_seconds = time_ms / 1000;
                setTime(time_seconds + _timezone_offset_hours * 3600);
            }
        }
    }
}

bool MicroROSManager::isTimeSynchronized() const {
    return rmw_uros_epoch_synchronized();
}

int64_t MicroROSManager::getTimeMillis() const {
    return rmw_uros_epoch_millis();
}

String MicroROSManager::getFormattedTime() const {
    if (!isTimeSynchronized()) {
        return "未同步";
    }
    
    char time_buf[25];
    snprintf(time_buf, sizeof(time_buf), "%04d-%02d-%02d %02d:%02d:%02d", 
             year(), month(), day(), hour(), minute(), second());
    return String(time_buf);
}
