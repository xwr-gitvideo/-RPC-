#include "thread_pool.h"
#include <iostream>
#include <sstream>

namespace thread_pool {

    //构建可动态调整线程数量的线程池
    ThreadPool::ThreadPool(const ThreadPoolStruct& config) 
        : config_(config)
        , stop_(false)
        , pool_state_(ThreadPoolState::RUNNING)
        , completed_tasks_(0)
        , failed_tasks_(0)
        , active_threads_(0)
        , total_task_time_(0.0) 
        , total_threads_(0) {
        
        // 预先分配线程和任务队列的空间
        workers_.reserve(config_.max_thread_count);
        thread_last_active_time_.reserve(config_.max_thread_count);

        // 只创建核心线程，非核心线程将在需要时动态创建
        for (size_t i = 0; i < config_.core_thread_count; ++i) {
            workers_.emplace_back(&ThreadPool::workerThread, this); 
            thread_last_active_time_.emplace_back(std::chrono::steady_clock::now());
            ++total_threads_;
        }
    }

        ThreadPool::ThreadPool(size_t threads)
            : stop_(false)
            , pool_state_(ThreadPoolState::RUNNING)
            , completed_tasks_(0)
            , failed_tasks_(0)
            , active_threads_(0)
            , total_task_time_(0.0)
            , total_threads_(0) {

            // 使用默认配置，但设置核心线程数和最大线程数为指定值
            config_.core_thread_count = threads;
            config_.max_thread_count = threads;
            config_.max_queue_size = 0;  // 无限制
            
            // 预分配容器空间，避免动态扩容
            workers_.reserve(threads);
            thread_last_active_time_.resize(threads);
            
            // 创建工作线程
            for(size_t i = 0; i < threads; ++i) {
                workers_.emplace_back(&ThreadPool::workerThread, this); // 创建工作线程
                thread_last_active_time_[i] = std::chrono::steady_clock::now();
            }
            total_threads_ = threads;
        }


    // 工作线程主函数：不断从任务队列中获取任务并执行，直到线程池停止
    void ThreadPool::workerThread() {
        //获取线程ID用于日志
        std::stringstream ss;
        ss << std::this_thread::get_id();
        std::string thread_id_str = ss.str();

        //记录线程最后活跃时间，用于管理非核心线程的空闲超时
        auto last_active_time = std::chrono::steady_clock::now();
        
        //工作线程主循环：不断从任务队列中获取任务并执行，直到线程池停止
        while (true) {
            TaskWrapper task_wrapper{}; //默认构造一个空任务包装器

            {
                std::unique_lock<std::mutex> lock(queue_mutex_);

                //1.等待任务或超时退出
                auto wait_timeout = config_.keep_alive_time;
                bool has_task = condition_.wait_for(lock, wait_timeout, [this]() {
                    return stop_ || (pool_state_ == ThreadPoolState::RUNNING && !tasks_.empty()) ||
                                    (pool_state_ == ThreadPoolState::STOPPING && !tasks_.empty());
                });

                 
                // 2.线程回收逻辑：如果没有获取到任务，且当前线程数大于核心线程数，并且空闲时间超过keep_alive_time，则退出该线程
                auto now = std::chrono::steady_clock::now();
                if (!has_task && total_threads_.load() > config_.core_thread_count && now - last_active_time >= config_.keep_alive_time) {
                    LOG_INFO("[ThreadPool] Worker thread {} exiting due to timeout.", thread_id_str);
                    --total_threads_; // 线程退出前减少线程计数
                    return;
                }

                // 3.线程池已停止且任务队列为空，退出线程
                if (stop_ || (pool_state_ == ThreadPoolState::STOPPED && tasks_.empty())) {
                    LOG_INFO("[ThreadPool] Worker thread {} exiting due to stop signal.", thread_id_str);
                    return; 
                }

                //4.处理暂停状态
                if (pool_state_ == ThreadPoolState::PAUSED) {
                    continue; // 暂停状态不处理任务，但保持线程存活
                }

                //5.获取任务并执行
                if (!tasks_.empty()) {
                    task_wrapper = std::move(const_cast<TaskWrapper&>(tasks_.top())); // 获取优先级最高的任务 
                    tasks_.pop();  // 从队列中移除任务
                    last_active_time = std::chrono::steady_clock::now(); // 更新线程最后活跃时间
                    LOG_INFO("[ThreadPool] Worker thread {} , current queue size: {}, active threads: {}, total threads: {}",
                        thread_id_str, tasks_.size(), active_threads_.load(), total_threads_.load() + 1);
             
                    //6.通知等待队列空间的生产者
                    if (config_.max_queue_size > 0 && tasks_.size() < config_.max_queue_size) {
                        not_full_condition_.notify_one();
                    }
                }
            } //释放锁，执行任务时不需要锁

            //7.执行任务并更新统计数据
            if (task_wrapper.valid()) {
                auto task_start_time = std::chrono::steady_clock::now(); // 记录任务开始执行时间
                active_threads_++; // 增加活跃线程计数
                
                try {
                    task_wrapper.execute(); // 执行任务
                    completed_tasks_++; // 增加已完成任务计数

                    auto task_end_time = std::chrono::steady_clock::now(); // 记录任务结束时间
                    auto task_duration = std::chrono::duration_cast<std::chrono::milliseconds>(task_end_time - task_start_time);

                    LOG_INFO("[ThreadPool] Thread {} completed task in {}ms, total completed: {}",
                        thread_id_str, task_duration.count(), completed_tasks_.load());

                } catch(const std::exception& e) {
                    //8.任务执行失败，记录失败信息
                    failed_tasks_++; // 增加失败任务计数
                    LOG_ERROR("[ThreadPool] Thread {} failed to execute task: {}, total failed: {}",
                        thread_id_str, e.what(), failed_tasks_.load());
                        
                } catch(...) {
                    failed_tasks_++; // 增加失败任务计数
                    LOG_ERROR("[ThreadPool] Thread {} failed to execute task due to unknown error, total failed: {}",
                        thread_id_str, failed_tasks_.load());
                }

                //9.更新统计信息
                auto task_end_time = std::chrono::steady_clock::now(); // 记录任务结束时间
                auto task_duration = std::chrono::duration_cast<std::chrono::milliseconds>(task_end_time - task_start_time);
                {
                    std::lock_guard<std::mutex> stats_lock(stats_mutex_); // 锁保护统计数据更新
                    total_task_time_ += task_duration.count(); // 累加任务执行时间
                }

                active_threads_--; // 减少活跃线程计数

                //10.如果线程池正在停止且没有活跃线程且任务队列为空，通知所有等待线程池停止的线程
                if (pool_state_ == ThreadPoolState::STOPPING && active_threads_.load() == 0 && tasks_.empty()) {
                    condition_.notify_all(); // 通知所有线程池停止等待的线程
                }
            }  
        } //while循环结束   
    }


    //暂停线程池，使用原子比较交换操作，确保状态转换的原子性只有在RUNNING状态才能转换到PAUSED状态
    void ThreadPool::pause() {
        auto expected = ThreadPoolState::RUNNING;
        if(pool_state_.compare_exchange_strong(expected, ThreadPoolState::PAUSED)) {
            condition_.notify_all();  // 唤醒所有等待的线程，让它们检查新状态
        }
    }

    //恢复线程池，使用原子比较交换操作，确保状态转换的原子性只有在PAUSED状态才能转换到RUNNING状态
    void ThreadPool::resume() {
        auto expected = ThreadPoolState::PAUSED;
        if(pool_state_.compare_exchange_strong(expected, ThreadPoolState::RUNNING)) {
            condition_.notify_all();  // 唤醒所有线程开始处理任务
        }
    }


    //优雅停止线程池：不接受新任务，并等待所有已接受的任务完成，直到超时
    bool ThreadPool::shutdown(std::chrono::milliseconds wait_timeout_ms) {
        ThreadPoolState expected = ThreadPoolState::RUNNING;
        // 只有在运行状态才能进入关闭中状态
        if(!pool_state_.compare_exchange_strong(expected, ThreadPoolState::STOPPING)) {
            // 如果已经在关闭或已停止，返回true
            return pool_state_ == ThreadPoolState::STOPPED;
        }
    
        // 通知所有线程继续处理队列中的任务
        condition_.notify_all();
    
        // 等待所有任务完成
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            bool tasks_completed = condition_.wait_for(lock, wait_timeout_ms, [this]
                                                       { return tasks_.empty() && active_threads_ == 0; });

            if (!tasks_completed) {
                // 超时，未完成所有任务
                return false;
            }

            // 设置为已停止状态
            pool_state_ = ThreadPoolState::STOPPED;
            stop_ = true;
        }

        // 通知所有线程退出
        condition_.notify_all();

        // 等待所有线程结束
        for (std::thread &worker : workers_) {
            if (worker.joinable())
            {
                worker.join();
            }
        }

        return true;
    }

    // 立即停止线程池：不接受新任务，并尝试立即停止所有正在执行的任务
    void ThreadPool::stopNow() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            pool_state_ = ThreadPoolState::STOPPED; // 设置状态为STOPPED
            stop_ = true;                           // 设置停止标志

            // 清空任务队列（直接丢弃）
            while (!tasks_.empty()) {
                tasks_.pop();
            }
        }

        condition_.notify_all(); // 唤醒所有线程，通知它们停止

        // 等待所有工作线程退出
        for (std::thread &worker : workers_) {
            if (worker.joinable())
            {
                worker.join();
            }
        }
    }

    //析构函数：确保线程池被正确停止并清理资源
    ThreadPool::~ThreadPool() {
        stopNow(); // 确保线程池被立即停止，清理所有资源
    }

    // 获取线程池状态
    ThreadPoolState ThreadPool::getState() const noexcept {
        return pool_state_.load(); // 直接返回当前状态
    }

    // 获取线程池统计信息
    ThreadPool::Stats ThreadPool::getStats() const {
        std::lock_guard<std::mutex> lock(stats_mutex_); // 锁保护统计数据读取
        ThreadPool::Stats stats;
        stats.active_threads = active_threads_.load();
        stats.completed_tasks = completed_tasks_.load();
        stats.failed_tasks = failed_tasks_.load();
        stats.average_task_time = (completed_tasks_ > 0) ? (total_task_time_ / completed_tasks_) : 0.0;
        return stats;
    }

    //获取任务队列中当前任务数量
    size_t ThreadPool::queueSize() const noexcept {
        std::lock_guard<std::mutex> lock(queue_mutex_); // 锁保护任务队列访问
        return tasks_.size();
    }


    // 调整线程数量：根据当前任务数量和活跃线程数量动态创建新的线程，前提是总线程数未达到最大线程数
    void ThreadPool::adjustThreadCount() {
        // 必须在queue_mutex已锁定的情况下调用
        if (total_threads_.load() < config_.max_thread_count && tasks_.size() > active_threads_.load()) {
            size_t new_thread_id = total_threads_++;  // 先增加线程计数，获取新线程的ID

            // 记录新线程的最后活跃时间，用于管理非核心线程的空闲超时
            if (new_thread_id < thread_last_active_time_.size()) {
                thread_last_active_time_[new_thread_id] = std::chrono::steady_clock::now();
            } else {
                thread_last_active_time_.emplace_back(std::chrono::steady_clock::now());
            }

            try {
                workers_.emplace_back(&ThreadPool::workerThread, this); // 创建新的工作线程
                LOG_INFO("[ThreadPool] Created new worker thread, total threads: {}/{}", 
                total_threads_.load(), config_.max_thread_count);
            } catch(const std::exception& e) {
                // 创建失败，回滚计数
                total_threads_--;
                LOG_INFO("[ThreadPool] Failed to create worker thread: {}", e.what());
            }
        }
    }


} // namespace thread_pool