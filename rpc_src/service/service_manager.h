#pragma once

#include <string>
#include <memory>
#include <unordered_map>
#include <future>
#include "service.h"
#include "log_manager.h"
#include "thread_pool.h"
#include "thread_pool_singleton.h"

namespace cookrpc {

    //单例服务管理器类
    class ServiceManager {
    public:
        //获取单例实例
        static ServiceManager& getInstance() {
            static ServiceManager instance;
            return instance;
        }

        //注册服务
        bool registerService(std::shared_ptr<Service> service);

        //获取服务
        std::shared_ptr<Service> getService(const std::string& service_name);

        //处理RPC请求同步版本的接口
        bool handleRpcRequest(const std::string& service_name, 
                              const std::string& method_name, 
                              const std::string& args, 
                              std::string& result);

        //处理RPC请求(异步版本)
        std::future<bool> handleRpcRequestAsync(const std::string& service_name, 
                                                const std::string& method_name, 
                                                const std::string& args, 
                                                std::shared_ptr<std::string>& result, 
                                                thread_pool::TaskPriority priority = thread_pool::TaskPriority::MEDIUM);

        //获取线程池统计信息
        thread_pool::ThreadPool::Stats getThreadPoolStats() const;

        //禁止复制和移动构造函数以及赋值运算符，以防止ServiceManager对象被意外复制或移动
        ServiceManager(const ServiceManager&) = delete;
        ServiceManager& operator=(const ServiceManager&) = delete;
        ServiceManager(ServiceManager&&) = delete;
        ServiceManager& operator=(ServiceManager&&) = delete;

    private:
        ServiceManager() = default;
        ~ServiceManager() = default;

        //处理RPC请求(同步版本)
        bool handleRpcRequestSync(const std::string& service_name, 
                              const std::string& method_name, 
                              const std::string& args, 
                              std::string& result);

    private:
        //服务映射表，key为服务名称，value为服务对象的智能指针
        std::unordered_map<std::string, std::shared_ptr<Service>> service_;

        mutable std::mutex mutex_;  //互斥锁，保护service_的并发访问

    };

  
} // namespace cookrpc