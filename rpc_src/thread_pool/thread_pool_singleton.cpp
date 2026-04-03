#include "thread_pool_singleton.h"

namespace thread_pool {

    std::unique_ptr<ThreadPool> ThreadPoolSingleton::instance_ = nullptr; // 初始化静态成员变量
    std::mutex ThreadPoolSingleton::mutex_; // 初始化静态互斥锁

    //默认初始化
    ThreadPool& ThreadPoolSingleton::getInstance(size_t threads) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!instance_) {
            instance_ = std::make_unique<ThreadPool>(threads); // 使用指定线程数创建线程池实例
            return *instance_; // 初始化成功
        }
        return *instance_; // 已经初始化过了，返回线程池实例
    }

    //使用自定义配置初始化
    ThreadPool& ThreadPoolSingleton::getInstance(const ThreadPoolStruct& config) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!instance_) {
            instance_ = std::make_unique<ThreadPool>(config); // 使用自定义配置创建线程池实例
            return *instance_; // 返回线程池实例
        }
        return *instance_; // 已经初始化过了，直接返回线程池实例
    }

    bool ThreadPoolSingleton::init() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!instance_) {
            instance_ = std::make_unique<ThreadPool>(std::thread::hardware_concurrency()); // 使用硬件并发线程数创建线程池实例
            return true; // 初始化成功
        }
        return false; // 已经初始化过了，返回false
    }

    bool ThreadPoolSingleton::init(const ThreadPoolStruct& config) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!instance_) {
            instance_ = std::make_unique<ThreadPool>(config); // 使用自定义配置创建线程池实例
            return true; // 初始化成功
        }
        return false; // 已经初始化过了，返回false
    }


} // namespace thread_pool