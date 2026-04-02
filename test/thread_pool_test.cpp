#include "thread_pool_singlethon.h"
#include "thread_pool.h"
#include "log_manager.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cassert>

using namespace thread_pool;

// 测试基本的任务提交和执行功能
void TestBasicEnqueue() {
    LOG_INFO("Starting TestBasicEnqueue...");

    auto& pool = ThreadPoolSingleton::getInstance();
    auto future1 = ThreadPoolSingleton::enqueue(TaskPriority::MEDIUM, []() {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return 42;
    });
    auto future2 = ThreadPoolSingleton::enqueue(TaskPriority::HIGH, []() {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        return 84;
    });

    assert(future1.get() == 42);
    assert(future2.get() == 84);

    LOG_INFO("TestBasicEnqueue passed.");
}

//测试任务优先级
void TestTaskPriority() {
    LOG_INFO("Starting TestTaskPriority...");

    auto& pool = ThreadPoolSingleton::getInstance();
    std::vector<int> results;
    std::mutex results_mutex;

    // 提交多个任务，优先级不同
    for (int i = 0; i < 10; ++i) {
        TaskPriority priority = (i % 3 == 0) ? TaskPriority::HIGH : 
                                (i % 3 == 1) ? TaskPriority::MEDIUM : TaskPriority::LOW;
        ThreadPoolSingleton::enqueue(priority, [i, priority, &results, &results_mutex]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(10 * (3 - static_cast<int>(priority)))); // 模拟不同优先级的执行时间
            std::lock_guard<std::mutex> lock(results_mutex);
            results.push_back(i);
        });
    }

    // 等待所有任务完成
    while (results.size() < 10) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    // 输出任务完成的顺序和优先级
    std::cout << "Task completion order (index:priority): ";
    for (size_t i = 0; i < results.size(); ++i) {
        TaskPriority priority = (results[i] % 3 == 0) ? TaskPriority::HIGH :
                                (results[i] % 3 == 1) ? TaskPriority::MEDIUM : TaskPriority::LOW;
        std::cout << results[i] << ":" << static_cast<int>(priority) << " ";
    }
    std::cout << std::endl;

    LOG_INFO("TestTaskPriority passed.");
}

// 测试动态线程创建
void TestDynamicThreadCreation() {
    LOG_INFO("Starting TestDynamicThreadCreation...");

    // 线程池配置初始化
    ThreadPoolStruct config;
    config.core_thread_count = 2;
    config.max_thread_count = 8;
    config.max_queue_size = 100;
    config.keep_alive_time = std::chrono::milliseconds(5000);
    ThreadPoolSingleton::init(config);

    auto& pool = ThreadPoolSingleton::getInstance();
    std::vector<std::future<void>> futures;

    // 提交大量任务，超过核心线程数，触发动态线程创建
    for (int i = 0; i < 50; ++i) {
        futures.push_back(ThreadPoolSingleton::enqueue(TaskPriority::MEDIUM, [i]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            LOG_INFO("Task {} completed", i);
        }));
    }

    // 等待所有任务完成
    for (auto& future : futures) {
        future.get();
    }

    LOG_INFO("TestDynamicThreadCreation passed.");
}

//测试优雅关闭
void TestGracefulShutdown() {
    LOG_INFO("Starting TestGracefulShutdown...");

    auto& pool = ThreadPoolSingleton::getInstance();
    std::vector<std::future<void>> futures;

    // 提交一些长时间运行的任务
    for (int i = 0; i < 10; ++i) {
        futures.push_back(ThreadPoolSingleton::enqueue(TaskPriority::MEDIUM, [i]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            LOG_INFO("Long task {} completed", i);
        }));
    }

    // 等待一段时间后优雅关闭线程池
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    bool shutdown_result = ThreadPoolSingleton::shutdown(std::chrono::milliseconds(6000));
    assert(shutdown_result); // 确保线程池成功关闭

    LOG_INFO("TestGracefulShutdown passed.");
}


//测试单例模式
void TestSingleton() {
    LOG_INFO("Starting TestSingleton...");

    auto& pool1 = ThreadPoolSingleton::getInstance();
    auto& pool2 = ThreadPoolSingleton::getInstance();

    assert(&pool1 == &pool2); // 确保获取到的实例是同一个

    LOG_INFO("TestSingleton passed.");
}

//测试异常处理
void TestExceptionHandling() {
    LOG_INFO("Starting TestExceptionHandling...");
    auto& pool = ThreadPoolSingleton::getInstance();
    auto future = ThreadPoolSingleton::enqueue(TaskPriority::MEDIUM, []() {
        throw std::runtime_error("Test exception");
    });
    try {
        future.get();

    } catch (const std::exception& e) {
        LOG_INFO("Caught expected exception: {}", e.what());
    }

    LOG_INFO("TestExceptionHandling passed.");
}

/*
int main() {
    TestSingleton();
    TestBasicEnqueue();
    TestTaskPriority();
    TestDynamicThreadCreation();
    TestGracefulShutdown();
    TestExceptionHandling();

    LOG_INFO("============ All tests passed =================");
    
    return 0;
}
*/