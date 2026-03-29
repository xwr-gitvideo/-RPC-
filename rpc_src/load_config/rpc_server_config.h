#pragma once

#include <string>
#include <nlohmann/json.hpp>
#include "log_manager.h"
#include "thread_pool_config.h"
#include "registry_config.h"
#include <memory>
#include <vector>
#include <cstdint>

using std::cout;
using std::endl;
using std::cerr;
using std::string;
using std::vector;

namespace cookrpc {

class RpcServerConfig {
public:
    //单例获取
    static RpcServerConfig &GetInstance() {
        static RpcServerConfig instance;
        return instance;
    }

    //初始化(从配置文件加载)
    bool InitRpcServerConfig(const string &config_file);

    //禁止拷贝和移动构造函数及赋值运算符
    RpcServerConfig(const RpcServerConfig &) = delete;
    RpcServerConfig &operator=(const RpcServerConfig &) = delete;
    RpcServerConfig(RpcServerConfig &&) = delete;
    RpcServerConfig &operator=(RpcServerConfig &&) = delete;

    //设置配置参数
    void SetMaxConnections(uint16_t max_connections) { max_connections_ = max_connections; }
    void SetServersIp(const string &servers_ip) { servers_ip_ = servers_ip; }
    void SetServersPort(uint16_t servers_port) { servers_port_ = servers_port; }
    void SetTimeout(uint32_t timeout) { timeout_ = timeout; }
    void SetServersNamePrefix(const string &servers_name_prefix) { servers_name_prefix_ = servers_name_prefix; }

    //获取配置参数
    uint16_t GetMaxConnections() const { return max_connections_; }
    const string &GetServersIp() const { return servers_ip_; }
    uint16_t GetServersPort() const { return servers_port_; }
    uint32_t GetTimeout() const { return timeout_; }
    const string &GetServersNamePrefix() const { return servers_name_prefix_; }

    //获取线程池配置对象
    const ThreadPoolConfig* GetThreadPoolConfig() const { return thread_pool_config_.get(); }

    //获取注册中心配置对象
    const ServiceRegistryConfig* GetServiceRegistryConfig() const { return service_registry_config_.get(); }

private:
    uint16_t max_connections_ = 0;  //服务器最大连接数
    string servers_ip_;             //服务器IP地址
    uint16_t servers_port_ = 0;     //服务器端口
    uint32_t timeout_ = 0;          //服务器超时时间（毫秒）
    string servers_name_prefix_;    //服务器名称前缀（用于注册中心服务命名）

    std::unique_ptr<ThreadPoolConfig> thread_pool_config_;           // 线程池配置
    std::unique_ptr<ServiceRegistryConfig> service_registry_config_; // 注册中心配置

    RpcServerConfig() : thread_pool_config_(std::make_unique<ThreadPoolConfig>()), 
                        service_registry_config_(std::make_unique<ServiceRegistryConfig>()) {} // 私有构造函数，禁止外部实例化
};

} //namespace cookrpc