#include "log_manager.h"
#include <thread>

void worker_thread(int id) {
    LOG_INFO("Thread {} started working", id);
    
    // 模拟工作
    for (int i = 0; i < 3; ++i) {
        LOG_DEBUG("Thread {} processing item {}", id, i);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    LOG_INFO("Thread {} finished", id);
}

int main() {
    // 初始化日志
    if (!Logger::GetInstance().Init("./logs")) {
        std::cerr << "Failed to initialize logger" << std::endl;
        return 1;
    }

    // 记录不同级别的日志
    LOG_TRACE("This is a trace message");
    LOG_DEBUG("Debug information: {}", 42);
    LOG_INFO("User logged in: {}", "john_doe");
    LOG_WARN("Disk space is low: {}%", 85);
    LOG_ERROR("Failed to connect to database");
    
    // 使用客户端专用宏
    CLIENT_INFO("Client connected from {}", "192.168.1.100");
    CLIENT_DEBUG("Client request: {}", "GET /api/data");
    CLIENT_ERROR("Client authentication failed");
    
    // 多线程日志测试
    std::vector<std::thread> threads;
    for (int i = 0; i < 3; ++i) {
        threads.emplace_back(worker_thread, i);
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    return 0;
}
