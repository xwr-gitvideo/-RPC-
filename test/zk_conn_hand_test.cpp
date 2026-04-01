#include "zk_conn_handler.h"
#include <iostream>
#include "registry_config.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <thread>
/*
int main() {
    try {
        // 1. 创建 ZkConnHandler 单例
        cookrpc::ZkConnHandler& zk_handler = cookrpc::ZkConnHandler::getInstance();

        // 2. 加载配置文件 
        std::string config_path = "/home/ubuntu/1_projects/xwr-rpc/config/rpc_server.json";
        
        // 先创建对象
        cookrpc::ServiceRegistryConfig registry_config;
        // 再调用成员函数
        if (!registry_config.InitRegistryConfig(config_path)) {
            std::cerr << "Failed to load registry configuration" << std::endl;
            return 1;
        }

        // 3. 读取 JSON 配置
        std::ifstream file(config_path);
        nlohmann::json config_json = nlohmann::json::parse(file);

        // 4. 初始化 ZK
        if (!zk_handler.initZkConnHandler(config_json)) {
            std::cerr << "Failed to initialize ZkConnHandler" << std::endl;
            return 1;
        }

        // 5. 测试获取服务器列表
        std::string zk_namespace = "/cookrpc/test_service";
        auto servers = zk_handler.getAllServers(zk_namespace);
        std::cout << "Servers: " << servers.size() << std::endl;

        // 6. 测试注册服务
        std::string service_name = "test_service";
        std::string service_address = "127.0.0.1:9999";
        zk_handler.registerService(service_name, service_address);

        // 7. 从配置注册服务
        zk_handler.registerServiceFromConfig(&registry_config);

        std::cout << "Test running... Press Ctrl+C to exit.\n";
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }
}

*/