#pragma once

#include <string>
#include <nlohmann/json.hpp>
#include <vector>
#include <cstdint>
#include <iostream>
#include "log_manager.h"

using std::string;
using std::vector;
using std::cout;
using std::cerr;
using std::endl;

namespace cookrpc {
    //负载均衡策略枚举
    enum class LoadBalanceStrategy {
        ROUND_ROBIN,        // 轮询
        RANDOM,             // 随机
        WEIGHT_ROUND_ROBIN  // 加权轮询
    };

    //注册节点配置信息
    struct RegistryInfo {
        string address;        // 主机地址
        uint16_t port;         // 端口
    };
    
    class ServiceRegistryConfig {
    public:
        ServiceRegistryConfig() = default;
        ~ServiceRegistryConfig() = default;

        //从json配置文件中初始化注册中心配置(注意：这里是文件路径)
        bool InitRegistryConfig(const string& config_file);

        //设置注册中心配置参数
        void SetServiceName(const string& service_name) { service_name_ = service_name;}
        void SetServiceVersion(const string& service_version) { service_version_ = service_version; }
      
        //获取注册中心配置参数
        const string& GetServiceName() const { return service_name_;}
        const string& GetServiceVersion() const { return service_version_; }
        const vector<RegistryInfo>& GetRegistryNodes() const { return registry_nodes_; }
        size_t GetRestryNodeSize() const { return registry_nodes_.size(); }


        //禁止拷贝和移动构造函数及赋值运算符
        ServiceRegistryConfig(const ServiceRegistryConfig&) = delete;
        ServiceRegistryConfig& operator=(const ServiceRegistryConfig&) = delete;
        ServiceRegistryConfig(ServiceRegistryConfig&&) = delete;
        ServiceRegistryConfig& operator=(ServiceRegistryConfig&&) = delete;
        
    private:
        vector<RegistryInfo> registry_nodes_; // 注册中心节点列表
        string service_name_;                 // 服务名称
        string service_version_;              // 服务版本
    };

} //namespace cookrpc