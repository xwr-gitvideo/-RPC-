#pragma once

#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <atomic>
#include <future>
#include <stdexcept>
#include <memory>
#include "log_manager.h"


// 线程池命名空间：用于处理 RPC 服务请求的异步任务执行
namespace thread_pool {

    // 任务优先级枚举：定义任务的优先级等级
    enum class TaskPriority {
        LOW,    // 低优先级任务
        MEDIUM, // 中等优先级任务
        HIGH,   // 高优先级任务
    };

    // 线程池状态枚举：表示线程池的当前状态
    enum class ThreadPoolState {
        RUNNING,   // 正在运行，可以接受和执行任务
        PAUSED,    // 暂停状态，不处理新任务，但保持线程存活
        STOPPING,  // 正在停止，不接受新任务，并且正在等待已接受的任务完成
        STOPPED    // 已停止
    };

    // 线程池配置结构体：包含线程池的各种配置参数
    struct ThreadPoolStruct {
        size_t core_thread_count = std::thread::hardware_concurrency();    // 核心线程数,默认为系统的硬件线程数
        size_t max_thread_count = std::thread::hardware_concurrency() * 2; // 最大线程数,默认为核心线程数的两倍
        size_t max_queue_size = 1000;                                      // 任务队列的最大容量
        std::chrono::milliseconds keep_alive_time{60000};                  // 非核心线程的空闲超时时间，默认为60秒
    };


    // 任务包装类：封装了一个可调用对象和其优先级，用于在线程池中管理和执行任务
    class TaskWrapper {
    public:
        // 构造函数
        TaskWrapper(std::function<void()>&& func, TaskPriority priority)
            : task_func(std::move(func)), task_priority(priority) {}

        TaskWrapper() : task_priority(TaskPriority::MEDIUM) {} // 默认构造函数，空任务默认优先级为中等

        // 检查任务是否有效
        bool valid() const {
            return static_cast<bool>(task_func); 
        }

        // 执行任务函数
        void execute() {
            if (valid()) {
                task_func();
            }
        }

        // 重载小于运算符，用于优先级比较，优先级高的任务被认为“小于”优先级低的任务，以便在优先队列中正确排序
        bool operator<(const TaskWrapper& other) const {
            return static_cast<int>(task_priority) < static_cast<int>(other.task_priority);
        }

    private:
        std::function<void()> task_func; // 任务函数
        TaskPriority task_priority;      // 任务优先级
    };


    class ThreadPool {
        public:

            struct Stats {
                size_t active_threads = 0;    // 当前活跃的线程数量
                size_t completed_tasks = 0;   // 已完成的任务数量
                size_t failed_tasks = 0;      // 失败的任务数量
                double average_task_time = 0; // 平均任务执行时间
            };

            // 构造函数：初始化线程池，默认线程数为系统的硬件线程数
            explicit ThreadPool(size_t threads = std::thread::hardware_concurrency());

            // 构造函数：使用配置结构体初始化线程池
            explicit ThreadPool(const ThreadPoolStruct& config);
                                
            // 暂停线程池：停止接受新任务，但继续执行已接受的任务
            void pause();
            // 恢复线程池：重新开始接受新任务
            void resume();

            // 优雅停止线程池：不接受新任务，并等待所有已接受的任务完成，直到超时
            bool shutdown(std::chrono::milliseconds timeout = std::chrono::milliseconds::max());
            // 立即停止线程池：不接受新任务，并尝试立即停止所有正在执行的任务
            void stopNow();

            // 获取线程池状态
            ThreadPoolState getState() const noexcept;

            // 获取线程池统计信息
            Stats getStats() const;
            // 获取线程池中当前线程数量
            size_t size() const noexcept { return workers_.size(); } 
            //获取任务队列中当前任务数量
            size_t queueSize() const noexcept;

            //析构函数
            ~ThreadPool(); 

            //禁止复制和移动构造函数以及赋值运算符，以防止线程池对象被意外复制或移动
            ThreadPool(const ThreadPool&) = delete;
            ThreadPool& operator=(const ThreadPool&) = delete;
            ThreadPool(ThreadPool&&) = delete;
            ThreadPool& operator=(ThreadPool&&) = delete;

        private:
            // 工作线程主函数(线程池核心函数，无限循环获取执行任务)
            void workerThread();

            // 管理线程函数：负责监控线程池状态，调整线程数量，并处理非核心线程的空闲超时
            void adjustThreadCount();

        private:
            //=== 线程管理 ===//
            std::vector<std::thread> workers_;            // 工作线程列表
            std::atomic<size_t> total_threads_{0};        // 当前线程池中的总线程数
            std::vector<std::chrono::steady_clock::time_point> thread_last_active_time_; // 线程最后活跃时间列表，用于管理非核心线程的空闲超时
            
            //=== 任务队列 ===//
            std::priority_queue<TaskWrapper> tasks_;      // 任务队列，使用优先级队列以确保高优先级任务先执行
            
            //=== 同步机制 ===//
            mutable std::mutex queue_mutex_;              // 保护任务队列的互斥锁
            std::condition_variable condition_;           // 任务可用条件变量
            std::condition_variable not_full_condition_;  // 任务队列未满条件变量
            
            //=== 线程池状态 ===//
            std::atomic<ThreadPoolState> pool_state_;     // 线程池状态，使用原子变量以确保线程安全
            std::atomic<bool> stop_;                      // 线程池停止标志，使用原子变量以确保线程安全

            // === 默认配置 === //
            ThreadPoolStruct config_;                     // 线程池配置参数

            //=== 统计数据 ===//
            mutable std::mutex stats_mutex_;             // 保护统计数据的互斥锁
            std::atomic<size_t> completed_tasks_{0};     // 已完成的任务数量
            std::atomic<size_t> failed_tasks_{0};        // 失败的任务数量
            std::atomic<size_t> active_threads_{0};      // 当前活跃的线程数量
            double total_task_time_{0.0};   // 任务总执行时间

        public:

            // 任务提交接口：提供一个模板方法来提交任务到线程池，内部调用线程池实例的enqueue方法
            template<typename Func, typename... Args>
            auto enqueue(TaskPriority priority, Func&& func, Args&&... args) 
                -> std::future<std::invoke_result_t<Func, Args...>> {
            using ReturnType = typename std::invoke_result_t<Func, Args...>;

            auto task = std::make_shared<std::packaged_task<ReturnType()>>(
                std::bind(std::forward<Func>(func), std::forward<Args>(args)...)
            );

            //2. 获取任务的 future 对象，以便调用者可以通过它来获取任务的执行结果
            std::future<ReturnType> result = task->get_future();

            {
                std::unique_lock<std::mutex> lock(queue_mutex_);

                //3. 检查线程池状态
                if (stop_) {
                    return std::future<ReturnType>(); // 返回一个默认构造的 future，表示任务未被接受
                }
          
                //4. 队列满时等待，直到有空间或线程池停止
                if (config_.max_queue_size > 0) {
                    not_full_condition_.wait(lock, [this]() {
                        return stop_ || tasks_.size() < config_.max_queue_size;
                    });
                    
                    if (stop_) {
                        return std::future<ReturnType>(); 
                    }
                }

                //5. 将任务添加到优先级队列中
                tasks_.emplace([task]() { (*task)(); }, priority); //Lambad表达式捕获shared_ptr

                //6. 日志记录任务提交信息
                std::string priority_str = (priority == TaskPriority::HIGH) ? "HIGH" : 
                                           (priority == TaskPriority::MEDIUM) ? "MEDIUM" : "LOW";
                LOG_INFO("[ThreadPool] Enqueued task with priority: {}, current queue size: {}, max queue size: {}, active threads: {}, total threads: {}",
                    priority_str, tasks_.size(), config_.max_queue_size, active_threads_.load(), total_threads_.load()); 

                //7. 动态线程创建：如果当前活跃线程数小于任务数量，并且总线程数未达到最大线程数，则创建新的线程来处理任务
                if (active_threads_.load() < tasks_.size() && total_threads_.load() < config_.max_thread_count) {
                    adjustThreadCount(); // 调整线程数量
                }

            }

            //8. 通知一个等待的工作线程有新任务可用
            condition_.notify_one(); 
            
            return result;
        }

    };
    
} // namespace thread_pool


