#include "service_registry.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cassert>

//测试连接
void TestConnection() {
    std::cout << "Test 1: Connection" << std::endl;

    try {
        ServiceRegistry registry("127.0.0.1:2181");
        assert(registry.isConnected());
        std::cout << "Connection test passed." << std::endl;

    } catch(const std::exception& e) {
        std::cout << "Connection test failed: " << e.what() << std::endl;
    }
}

//测试服务注册
void TestServiceRegistration() {
    std::cout << "Test 2: Service Registration" << std::endl;

    try {
        ServiceRegistry registry("127.0.0.1:2181");

        bool success = registry.registerService("test_service", "127.0.0.1:9999");
        assert(success);
        std::cout << "Service registration test passed." << std::endl;

    } catch(const std::exception& e) {
        std::cout << "Service registration test failed: " << e.what() << std::endl;
    }
}

//测试重复注册
void TestDuplicateRegistration() {
    std::cout << "Test 3: Duplicate Service Registration" << std::endl;

    try {
        ServiceRegistry registry("127.0.0.1:2181");

        bool first = registry.registerService("test_service", "127.0.0.1:9999");
        assert(first);

        bool second = registry.registerService("test_service", "127.0.0.1:9999");
        assert(second);

        std::cout << "Duplicate service registration test passed." << std::endl;

    } catch(const std::exception& e) {
        std::cout << "Duplicate service registration test failed: " << e.what() << std::endl;
    }
}

//测试无效连接
void TestInvalidConnection() {
    std::cout << "Test 4: Invalid Connection" << std::endl;

    try {
        ServiceRegistry registry("invalid_host:2181");
        //等待连接超时
        std::cout << "passed connection timeout handled" << std::endl;
        
    } catch(const std::exception& e) {
        std::cout << "Invalid connection test failed: " << e.what() << std::endl;
    }
}

/*
int main() {
    std::cout << "Starting ServiceRegistry tests..." << std::endl;

    TestConnection();
    TestServiceRegistration();
    TestDuplicateRegistration(); 
    TestInvalidConnection();

    std::cout << "All tests completed." << std::endl;
    return 0;
}
*/

/*
int main() {
    try {
        //1.创建 ServiceRegistry 对象，连接到 ZooKeeper 服务器
        ServiceRegistry registry("127.0.0.1:2181"); 

        //2.检查连接状态，如果没有连接成功，输出错误信息并退出程序
        if (!registry.isConnected()) {
            std::cout << "Failed to connect to ZooKeeper. Please ensure the server is running and accessible." << std::endl;
            return 1;
        }

        //3.注册服务
        std::string service_name = "test_service";
        std::string service_address = "192.168.1.100:8001";

        if (registry.registerService(service_name, service_address)) {
            std::cout << "Service registered successfully: " << service_name << " at " << service_address << std::endl;
        } else {
            std::cout << "Failed to register service: " << service_name << std::endl;
            return 1;
        }

        //测试服务发现
        auto instances = registry.discoverService(service_name);
        for (const auto& addr : instances) {
            std::cout << "Found instance: " << addr << std::endl;
        }

        //4.保持运行
        std::cout << "Service is running..." << std::endl;
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(5));

            if (!registry.isConnected()) {
                std::cout << "Lost connection to ZooKeeper. Attempting to reconnect..." << std::endl;
                
                break; 
            }
        }


    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
*/
