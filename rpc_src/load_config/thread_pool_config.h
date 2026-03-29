#pragma once

#include <string>
#include <cstdint>
#include "log_manager.h"
#include <nlohmann/json.hpp>

using std::string;
using std::cout;
using std::cerr;
using std::endl;

namespace cookrpc {

    class ThreadPoolConfig {
    public:
        ThreadPoolConfig() = default;
        ~ThreadPoolConfig() = default;

        //线程池的配置相对稳定，一旦确定后通常不需要频繁更改。因此，将配置信息以对象的形式传递可以满足这种稳定性需求，并且在程序启动时就可以完成初始化。
        //注册服务、服务器和客户端这些组件的配置可能需要根据不同的环境（如开发、测试、生产）进行调整。通过使用外部配置文件，可以方便地在不同环境中切换配置，而不需要重新编译代码。

        //从封装json配置文件对象中初始化线程池配置（注意：这里是json对象，不是文件）
        bool InitThreadPoolConfig(const nlohmann::json& config);

        //获取线程池配置参数
        uint16_t GetMaxThreads() const { return max_threads_; }
        uint32_t GetQueueSize() const { return queue_size_; }
        uint32_t GetKeepAliveTime() const { return keep_alive_time_; }
        uint32_t GetCoreThreads() const { return core_threads_; }

        //设置线程池配置参数
        void SetMaxThreads(uint16_t max_threads) { max_threads_ = max_threads; }
        void SetQueueSize(uint32_t queue_size) { queue_size_ = queue_size; }
        void SetKeepAliveTime(uint32_t keep_alive_time) { keep_alive_time_ = keep_alive_time; }
        void SetCoreThreads(uint32_t core_threads) { core_threads_ = core_threads; }

        //禁止拷贝和移动构造函数及赋值运算符
        ThreadPoolConfig(const ThreadPoolConfig&) = delete;
        ThreadPoolConfig& operator=(const ThreadPoolConfig&) = delete;
        ThreadPoolConfig(ThreadPoolConfig&&) = delete;
        ThreadPoolConfig& operator=(ThreadPoolConfig&&) = delete;

    private:
            uint16_t max_threads_ = 0;     //线程池最大线程数
            uint32_t queue_size_ = 0;      //线程池任务队列大小
            uint32_t keep_alive_time_ = 0; //线程空闲存活时间（秒）
            uint32_t core_threads_ = 0;    //核心线程数
    };
}

