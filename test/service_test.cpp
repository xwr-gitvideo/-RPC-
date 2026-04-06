#include "service_manager.h"
#include "rpc_service.h"
#include "thread_pool.h"
#include <cassert>
#include <iostream>
#include <future>
#include <nlohmann/json.hpp>

// ===================== 全部重命名，避免重复定义 =====================
void ServiceTest_Registration() {
    std::cout << "Test 1: Service Registration" << std::endl;
    auto& mgr = cookrpc::ServiceManager::getInstance();
    auto service = std::make_shared<cookrpc::RpcService>();

    assert(mgr.registerService(service));
    assert(!mgr.registerService(service));

    std::cout << "  PASSED" << std::endl;
}

void ServiceTest_Lookup() {
    std::cout << "Test 2: Service Lookup" << std::endl;
    auto& mgr = cookrpc::ServiceManager::getInstance();

    auto service = mgr.getService("RpcService");
    assert(service != nullptr);
    assert(service->getServiceName() == "RpcService");

    auto null_service = mgr.getService("NonExistentService");
    assert(null_service == nullptr);

    std::cout << "  PASSED" << std::endl;
}

void ServiceTest_SyncRequest() {
    std::cout << "Test 3: Sync Request Handling" << std::endl;
    auto& mgr = cookrpc::ServiceManager::getInstance();
    std::string args = R"({"message":"Hello"})";
    std::string result;

    bool success = mgr.handleRpcRequest("RpcService", "Echo", args, result);
    assert(success);
    assert(!result.empty());

    std::cout << "  Result: " << result << std::endl;
    std::cout << "  PASSED" << std::endl;
}

void ServiceTest_UnknownMethod() {
    std::cout << "Test 4: Unknown Method" << std::endl;
    auto& mgr = cookrpc::ServiceManager::getInstance();
    std::string args = R"({})";
    std::string result;

    bool success = mgr.handleRpcRequest("RpcService", "UnknownMethod", args, result);
    assert(!success);

    std::cout << "  PASSED" << std::endl;
}

void ServiceTest_UnknownService() {
    std::cout << "Test 5: Unknown Service" << std::endl;
    auto& mgr = cookrpc::ServiceManager::getInstance();
    std::string args = R"({})";
    std::string result;

    bool success = mgr.handleRpcRequest("UnknownService", "Echo", args, result);
    assert(!success);

    std::cout << "  PASSED" << std::endl;
}

void ServiceTest_ConcurrentRequests() {
    std::cout << "Test 6: Concurrent Requests" << std::endl;
    auto& mgr = cookrpc::ServiceManager::getInstance();
    std::string args = R"({"message":"Async Hello "})";
    std::string args2 = R"({"message":"Async Hello World "})";
    std::string args3 = R"({"message":"Async Hello World abc "})";

    //  每个任务独立一个 result，不共享，就不会崩溃！
    std::vector<std::future<bool>> futures;
    std::vector<std::shared_ptr<std::string>> results;

    for (int i = 0; i < 50; ++i) {
        auto result = std::make_shared<std::string>();
        results.push_back(result);
        futures.push_back(mgr.handleRpcRequestAsync("RpcService", "Echo", args3, result, thread_pool::TaskPriority::MEDIUM));
    }
        for (int i = 0; i < 50; ++i) {
        auto result = std::make_shared<std::string>();
        results.push_back(result);
        futures.push_back(mgr.handleRpcRequestAsync("RpcService", "Echo", args2, result, thread_pool::TaskPriority::LOW));
    }
        for (int i = 0; i < 50; ++i) {
        auto result = std::make_shared<std::string>();
        results.push_back(result);
        futures.push_back(mgr.handleRpcRequestAsync("RpcService", "Echo", args, result, thread_pool::TaskPriority::HIGH));
    }


    for (auto& future : futures) {
        bool success = future.get();
        assert(success);
    }

    std::cout << "  Result: " << *results[0] << std::endl;
    std::cout << "  PASSED" << std::endl;
}

// ===================== 正确 main 函数，保证可执行 =====================
int main() {
    ServiceTest_Registration();
    ServiceTest_Lookup();
    ServiceTest_SyncRequest();
    ServiceTest_UnknownMethod();
    ServiceTest_UnknownService();
    ServiceTest_ConcurrentRequests();

    std::cout << "All service tests passed!" << std::endl;
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0;
}