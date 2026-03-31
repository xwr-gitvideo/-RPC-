#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

#include <zookeeper/zookeeper.h>
#include <zookeeper/zookeeper_version.h>
#include <zookeeper/proto.h>

#ifdef __cplusplus
}
#endif

#include <atomic>
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <nlohmann/json.hpp>
#include "log_manager.h"
#include "load_balancer.h"
#include "service_registry.h"
#include "registry_config.h"
                
namespace cookrpc {

    class ZkConnHandler {
    public:
        //获取单例实例
        static ZkConnHandler &getInstance() {
            static ZkConnHandler instance;
            return instance;
        }

        //禁止拷贝赋值移动
        ZkConnHandler(const ZkConnHandler&) = delete;
        ZkConnHandler& operator=(const ZkConnHandler&) = delete;
        ZkConnHandler(const ZkConnHandler&&) = delete;
        ZkConnHandler& operator=(const ZkConnHandler&&) = delete;

        //初始化ZooKeeper连接处理器，JSON格式的配置
        bool initZkConnHandler(const nlohmann::json &config);

        //获取指定命名空间（路径）下的所有服务器列表
        std::vector<std::string> getAllServers(const std::string& zk_namespace);

        //获取单个服务器地址（服务发现+负载均衡）
        std::string getServer(const std::string& zk_namespace);

        //注册单个服务
        bool registerService(const std::string &service_name, const std::string &service_address);

        //从配置文件批量注册服务
        bool registerServiceFromConfig(const cookrpc::ServiceRegistryConfig* registry_config);

        //获取ServiceRegistry实例
        ServiceRegistry* getServiceRegistry() { return service_registry_.get(); }
        const ServiceRegistry* getServiceRegistry() const { return service_registry_.get(); }

        //ServiceRegistry实例是否为空
        bool hasServiceRegistry() const { return service_registry_ != nullptr; }

        //获取或创建ServiceRegistry实例
        ServiceRegistry* getOrCreateServiceRegistry();

        //确保ZooKeeper连接可用(连接不存在就创建，连接断开就重新连接)
        bool ensureZkConnection();

        //更新服务器列表
        void updateServersFromZk(const std::string& zk_namespace);

        void setZkHost(const std::string host);               //设置ZooKeeper主机地址
        void setZkPort(const std::string port);               //设置ZooKeeper 端口 
        void setZkNamespace(const std::string& zk_namespace); //设置ZooKeeper 命名空间
        void setZkRetryInterval(int seconds);                 //设置重试间隔

        //清理资源
        void cleanup();

        //析构函数（RAII）
        ~ZkConnHandler();

    private:
        //私有构造，单例模式
        ZkConnHandler() : zk_client_(nullptr), running_(false), service_registry_(nullptr) {}

        //监听 ZooKeeper 的连接状态变化
        static void global_watcher(zhandle_t *zh, int type, int state, const char* path, void* watcherCtx);

        //创建 ServiceRegistry 实例(内部使用)
        bool createServiceRegistryIfNeeded();

        //初始化 ZooKeeper 客户端
        bool initZkClient();

        // 子节点变化监听器（静态成员函数）
        static void childrenWatcher(zhandle_t* zh, int type, int state, const char* path, void* watcherCtx);
    
        // 监听指定路径的子节点变化
        bool watchServers(const std::string& zk_namespace);

    private:
        //成员变量
        std::atomic<bool> running_;            //运行状态
        std::chrono::seconds retry_interval_;  //重试间隔

        std::mutex mutex_;                     //保护成员变量访问
        std::mutex servers_mutex_;             //保护服务器列表
        std::vector<std::string> servers_;     //服务器列表

        zhandle_t *zk_client_;                 //ZooKeeper 客户端句柄

        //配置参数
        std::string zh_host_;                  //ZooKeeper 主机地址
        int zk_port_;                          //ZooKeeper 端口
        std::string zk_namespace_;             //ZooKeeper 的路径前缀

        //ServiceRegistry 实例，（智能指针自动管理）
        std::unique_ptr<ServiceRegistry> service_registry_;  //服务注册中心实例

        std::string watched_namespace_;        //当前正在监听的命名空间（路径）
        std::mutex watch_mutex_;               //保护 watched_namespace_ 访问

    };

} // namespace cookrpc