#include "service_manager.h"
#include <mutex>

namespace cookrpc {

    bool ServiceManager::registerService(std::shared_ptr<Service> service) {
        if (!service) {
            LOG_ERROR("Attempted to register a null service.");
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        std::string service_name = service->getServiceName();

        if (service_.find(service_name) != service_.end()) {
            LOG_ERROR("Service already registered: " + service_name);
            return false;
        }

        service_[service_name] = service;
        LOG_INFO("Service registered successfully: " + service_name);
        return true;
    }

    std::shared_ptr<Service> ServiceManager::getService(const std::string& service_name) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = service_.find(service_name);
        if (it != service_.end()) {
            return it->second;
        }
        else {
            LOG_ERROR("Service not found: " + service_name);
            return nullptr;
        }
    }

    bool ServiceManager::handleRpcRequestSync(const std::string& service_name,
        const std::string& method_name,
        const std::string& args,
        std::string& result) {
        return handleRpcRequest(service_name, method_name, args, result);
    }

    bool ServiceManager::handleRpcRequest(const std::string& service_name,
        const std::string& method_name,
        const std::string& args,
        std::string& result) {
        auto service = getService(service_name);
        if (!service) {
            LOG_ERROR("Service not found: " + service_name);
            return false;
        }

        bool success = service->handleRequest(method_name, args, result);
        if (!success) {
            LOG_ERROR("Error handling RPC request for service: {}, method: {}", service_name, method_name);
            return false;
        }

        LOG_INFO("RPC request handled successfully for service: {}, method: {}", service_name, method_name);
        return true;
    }

    std::future<bool> ServiceManager::handleRpcRequestAsync(const std::string& service_name,
        const std::string& method_name,
        const std::string& args,
        std::shared_ptr<std::string>& result,
        thread_pool::TaskPriority priority) {
        if (!thread_pool::ThreadPoolSingleton::exists()) {
            thread_pool::ThreadPoolSingleton::init();
            LOG_INFO("Thread pool initialized with default threads.");
        }

        return thread_pool::ThreadPoolSingleton::getInstance().enqueue(priority,
            [this, service_name, method_name, args, result]() -> bool {
                return this->handleRpcRequestSync(service_name, method_name, args, *result);
            });
    }

    thread_pool::ThreadPool::Stats ServiceManager::getThreadPoolStats() const {
        if (thread_pool::ThreadPoolSingleton::exists()) {
            return thread_pool::ThreadPoolSingleton::getStats();
        }
        else {
            LOG_WARN("Thread pool not initialized. Returning default stats.");
            return thread_pool::ThreadPool::Stats{};
        }
    }

} // namespace cookrpc