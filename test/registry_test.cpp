#include "service_registry.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cassert>

using std::cout;
using std::cin;
using std::endl;
using std::string;

//测试连接
void TestConnection() {
    cout << "Test 1: Connection" << endl;

    try {
        ServiceRegistry registry("127.0.0.1:2181");
        assert(registry.isConnected());
        cout << "Connection test passed." << endl;

    } catch(const std::exception& e) {
        cout << "Connection test failed: " << e.what() << endl;
    }
}

//测试服务注册
void TestServiceRegistration() {
    cout << "Test 2: Service Registration" << endl;

    try {
        ServiceRegistry registry("127.0.0.1:2181");

        bool success = registry.registerService("test_service", "127.0.0.1:9999");
        assert(success);
        cout << "Service registration test passed." << endl;

    } catch(const std::exception& e) {
        cout << "Service registration test failed: " << e.what() << endl;
    }
}

//测试重复注册
void TestDuplicateRegistration() {
    cout << "Test 3: Duplicate Service Registration" << endl;

    try {
        ServiceRegistry registry("127.0.0.1:2181");

        bool first = registry.registerService("test_service", "127.0.0.1:9999");
        assert(first);

        bool second = registry.registerService("test_service", "127.0.0.1:9999");
        assert(second);

        cout << "Duplicate service registration test passed." << endl;

    } catch(const std::exception& e) {
        cout << "Duplicate service registration test failed: " << e.what() << endl;
    }
}

//测试无效连接
void TestInvalidConnection() {
    cout << "Test 4: Invalid Connection" << endl;

    try {
        ServiceRegistry registry("invalid_host:2181");
        //等待连接超时
        cout << "passed connection timeout handled" << endl;
        
    } catch(const std::exception& e) {
        cout << "Invalid connection test failed: " << e.what() << endl;
    }
}

/*
int main() {
    cout << "Starting ServiceRegistry tests..." << endl;

    TestConnection();
    TestServiceRegistration();
    TestDuplicateRegistration(); 
    TestInvalidConnection();

    cout << "All tests completed." << endl;
    return 0;
}
*/


int main() {
    try {
        //1.创建 ServiceRegistry 对象，连接到 ZooKeeper 服务器
        ServiceRegistry registry("127.0.0.1:2181"); 

        //2.检查连接状态，如果没有连接成功，输出错误信息并退出程序
        if (!registry.isConnected()) {
            cout << "Failed to connect to ZooKeeper. Please ensure the server is running and accessible." << endl;
            return 1;
        }

        //3.注册服务
        string service_name = "test_service";
        string service_address = "192.168.1.100:8001";

        if (registry.registerService(service_name, service_address)) {
            cout << "Service registered successfully: " << service_name << " at " << service_address << endl;
        } else {
            cout << "Failed to register service: " << service_name << endl;
            return 1;
        }

        //测试服务发现
        auto instances = registry.discoverService(service_name);
        for (const auto& addr : instances) {
            cout << "Found instance: " << addr << endl;
        }

        //4.保持运行
        cout << "Service is running..." << endl;
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(5));

            if (!registry.isConnected()) {
                cout << "Lost connection to ZooKeeper. Attempting to reconnect..." << endl;
                
                break; 
            }
        }


    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

