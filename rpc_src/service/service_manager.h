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

    // ===========内联实现============ //

    //注册服务的实现
    bool ServiceManager::registerService(std::shared_ptr<Service> service) {
        // 1. 检查服务对象是否为空
        if (!service) {
            LOG_ERROR("Attempted to register a null service.");
            return false;
        }

        // 2.加锁保护service_的并发访问
        std::lock_guard<std::mutex> lock(mutex_);

        // 3. 获取服务名称
        std::string service_name = service->getServiceName();

        // 4. 检查服务是否已经注册
        if (service_.find(service_name) != service_.end()) {
            LOG_ERROR("Service already registered: " + service_name);
            return false;
        }
        // 5. 注册服务
        service_[service_name] = service;
        LOG_INFO("Service registered successfully: " + service_name);

        return true;
    }

    //获取服务的实现
    std::shared_ptr<Service> ServiceManager::getService(const std::string& service_name) {
        // 1.加锁保护service_的并发访问
        std::lock_guard<std::mutex> lock(mutex_);

        // 2. 查找服务
        auto it = service_.find(service_name);
        if (it != service_.end()) {
            return it->second;

        } else {
            LOG_ERROR("Service not found: " + service_name);
            return nullptr;
        }

    }

    //处理RPC请求(同步版本)的接口实现
     bool ServiceManager::handleRpcRequestSync(const std::string& service_name, 
                                            const std::string& method_name, 
                                            const std::string& args, 
                                            std::string& result) {
        // 直接调用同步版本实现
        return handleRpcRequest(service_name, method_name, args, result);
    }

    //处理RPC请求(同步版本)的实现
    bool ServiceManager::handleRpcRequest(const std::string& service_name, 
                                        const std::string& method_name, 
                                        const std::string& args, 
                                        std::string& result) {
        // 1. 获取服务对象
        auto service = getService(service_name);
        if (!service) {
            LOG_ERROR("Service not found: " + service_name);
            return false;
        }

        // 2. 调用服务对象的handleRequest方法处理RPC请求
        bool success = service->handleRequest(method_name, args, result);
        if (!success) {
            LOG_ERROR("Error handling RPC request for service: {}, method: {}", service_name, method_name);
            return false;
        }
      
        // 3. 处理成功
        LOG_INFO("RPC request handled successfully for service: {}, method: {}", service_name, method_name);
        return true;
    }

    //处理RPC请求(异步版本)的实现，异步需要智能指针来保证result在异步任务执行期间的生命周期,并且需要优先级参数来支持不同优先级的任务调度
    std::future<bool> ServiceManager::handleRpcRequestAsync(const std::string& service_name, 
                                                            const std::string& method_name, 
                                                            const std::string& args, 
                                                            std::shared_ptr<std::string>& result, 
                                                            thread_pool::TaskPriority priority) {
        // 1.确保线程池已经初始化
        if (!thread_pool::ThreadPoolSingleton::exists()) {
            thread_pool::ThreadPoolSingleton::init();
            LOG_INFO("Thread pool initialized. with default threads.");
        }

        // 2. 提交异步任务到线程池
        return thread_pool::ThreadPoolSingleton::getInstance(std::thread::hardware_concurrency()).enqueue(priority, 
            [this,service_name, method_name, args, result]() -> bool {
                return this->handleRpcRequestSync(service_name, method_name, args, *result);
            });

    }

    //获取线程池统计信息的实现
    thread_pool::ThreadPool::Stats ServiceManager::getThreadPoolStats() const {
        // 1.确保线程池已经初始化
        if (thread_pool::ThreadPoolSingleton::exists()) {
            return thread_pool::ThreadPoolSingleton::getStats();

        } else {
            LOG_WARN("Thread pool not initialized. Returning default stats.");
            return thread_pool::ThreadPool::Stats{}; // 返回空的统计信息
        }
    }

    
} // namespace cookrpc