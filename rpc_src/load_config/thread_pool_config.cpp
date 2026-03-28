#include "thread_pool_config.h"

namespace cookrpc {

    bool ThreadPoolConfig::InitThreadPoolConfig(const nlohmann::json& config) {
        try {
            // 从JSON对象中提取线程池配置参数，并设置成员变量(使用value（）方法提供默认值)
            SetMaxThreads(config.value("max_threads", 10));
            SetCoreThreads(config.value("core_threads", 8));
            SetQueueSize(config.value("queue_size", 10000));
            SetKeepAliveTime(config.value("keep_alive_time", 60));

            // 验证配置参数的合理性
            if (core_threads_ > max_threads_) {
                LOG_ERROR("Core threads ({}) cannot be greater than max threads ({})", 
                    core_threads_, max_threads_);
                return false;
            }

            if (max_threads_ == 0) {
                LOG_ERROR("Max threads must be greater than 0");
                return false;
            }

            LOG_INFO("ThreadPool Config loaded: max_threads={}, core_threads={}, queue_size={}, keep_alive_time={}",
                max_threads_, core_threads_, queue_size_, keep_alive_time_);

            return true;
        } catch(const std::exception& e) {
            LOG_ERROR("Failed to initialize ThreadPoolConfig: {}", e.what());
            return false;
        }
           
    }

}