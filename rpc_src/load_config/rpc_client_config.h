#pragma once

#include <iostream>
#include <string>
#include <fstream>
#include <cstdint>
#include <nlohmann/json.hpp>
#include "thread_pool_config.h"
#include "registry_config.h"
#include "log_manager.h"

using std::cout;
using std::endl;
using std::string;

namespace cookrpc {

    class RpcClientConfig {
    public:
        //单例模式获取RpcClientConfig实例
        static RpcClientConfig& GetInstance() {
            static RpcClientConfig instance;
            return instance;
        }

        //从配置文件加载RPC客户端配置参数(注意：这里是文件路径)
        bool InitRpcClientConfig(const string& config_filename);

        //禁止拷贝和移动构造函数及赋值运算符
        RpcClientConfig(const RpcClientConfig&) = delete;
        RpcClientConfig& operator=(const RpcClientConfig&) = delete;
        RpcClientConfig(RpcClientConfig&&) = delete;
        RpcClientConfig& operator=(RpcClientConfig&&) = delete;

        //设置配置参数
        void SetZkHost(const string& zk_host) { zk_host_ = zk_host; }
        void SetZkPort(int zk_port) { zk_port_ = zk_port; }
        void SetZkNamespace(const string& zn_namespace) { zn_namespace_ = zn_namespace; }
        void SetServerPort(int server_port) { server_port_ = server_port; }
        void SetTimeoutMs(int timeout_ms) { timeout_ms_ = timeout_ms; }
        void SetRetryTimes(int retry_times) { retry_times = retry_times; }

        int GetZkPort() const { return zk_port_; }
        const string& GetZkHost() const { return zk_host_; }
        const string& GetZkNamespace() const { return zn_namespace_; }
        int GetServerPort() const { return server_port_; }
        int GetTimeoutMs() const { return timeout_ms_; }
        int GetRetryTimes() const { return retry_times; }

    private:
        string zn_namespace_;   // ZooKeeper命名空间
        string zk_host_;        // ZooKeeper主机地址
        int zk_port_;           // ZooKeeper端口
        int server_port_;       // 服务器端口
        int timeout_ms_ = 3000; // 超时时间（毫秒）
        int retry_times = 3;    // 重试次数

        RpcClientConfig() = default;  // 私有构造函数，禁止外部实例化
    };
}  //namespace cookrpc