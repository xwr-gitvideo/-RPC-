#pragma once

#include "thread_pool.h"

namespace thread_pool {

    class ThreadPoolSingleton {
    public:
        //获取实例：提供一个全局访问点来获取线程池实例，支持默认配置和自定义配置两种方式
        static ThreadPool& getInstance(size_t threads = std::thread::hardware_concurrency());
        static ThreadPool& getInstance(const ThreadPoolStruct& config);

        //初始化,使用默认配置或自定义配置初始化线程池实例，返回是否成功
        static bool init();
        static bool init(const ThreadPoolStruct& config);

        //任务提交接口：提供一个静态方法来提交任务到线程池，内部调用线程池实例的enqueue方法
        template<typename Func, typename... Args>
        static auto enqueue(TaskPriority priority, Func&& func, Args&&... args) 
            -> std::future<std::invoke_result_t<Func, Args...>> {
            return getInstance().enqueue(priority, std::forward<Func>(func), std::forward<Args>(args)...);
        }

        //获取统计信息
        static ThreadPool::Stats getStats() { return instance_->getStats(); }
        //获取任务队列大小        
        static size_t queueSize() { return instance_->queueSize(); }
        //获取线程池状态        
        static ThreadPoolState getState() { return instance_->getState(); }
        //获取线程池中当前线程数量        
        static size_t size() { return instance_->size(); }

        //控制线程池状态
        static void pause() { instance_->pause(); }
        static void resume() { instance_->resume(); }
        static bool shutdown(std::chrono::milliseconds timeout = std::chrono::milliseconds::max()) { return instance_->shutdown(timeout); }
        static void stopNow() { instance_->stopNow(); }

        //检查线程池是否已经初始化
        static bool exists() {
            std::lock_guard<std::mutex> lock(mutex_);
            return static_cast<bool>(instance_);
        }

        
        //禁止复制和移动构造函数以及赋值运算符，以防止单例对象被意外复制或移动
        ThreadPoolSingleton(const ThreadPoolSingleton&) = delete;
        ThreadPoolSingleton& operator=(const ThreadPoolSingleton&) = delete;
        ThreadPoolSingleton(ThreadPoolSingleton&&) = delete;
        ThreadPoolSingleton& operator=(ThreadPoolSingleton&&) = delete;


    private:
        ThreadPoolSingleton() = default;             // 私有构造函数，防止外部实例化

    private:
        static std::unique_ptr<ThreadPool> instance_; // 线程池实例的唯一指针
        static std::mutex mutex_;                     // 保护实例创建的互斥锁

    };


} // namespace thread_pool