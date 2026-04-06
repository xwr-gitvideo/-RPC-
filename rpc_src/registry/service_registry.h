#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <zookeeper/zookeeper.h>
#include "log_manager.h"

class ServiceRegistry { 
    public:
        // 构造函数，接受 ZooKeeper 服务器的地址（例如 "localhost:2181"）并初始化连接。
        ServiceRegistry(const std::string& zk_hosts); 

        // 构造函数重载，接受一个已经存在的 ZooKeeper 连接句柄，允许复用连接。
        ServiceRegistry(zhandle_t* existing_zk_handle);

        // 析构函数，负责关闭与 ZooKeeper 服务器的连接并进行必要的清理工作。
        ~ServiceRegistry(); 

        // 注册服务函数，接受服务名称和服务地址（例如 "127.0.0.1:8080"），将服务信息注册到 ZooKeeper 中，并返回一个布尔值表示注册是否成功。
        bool registerService(const std::string& service_name, const std::string& service_address); 

        // 检查当前与 ZooKeeper 服务器的连接状态，返回一个布尔值表示是否已连接。
        bool isConnected() const; 


        //服务发现
        std::vector<std::string> discoverService(const std::string& service_name);

    private:
        // 这是一个静态成员函数，作为 ZooKeeper 连接状态变化的全局回调函数。
        // 当客户端与 ZooKeeper 服务器的连接状态发生变化时（例如连接成功、连接断开等），ZooKeeper 会调用这个函数来通知客户端。
        // 通过这个回调函数，客户端可以更新自己的连接状态，并在需要时重新建立连接或执行其他相关操作。
        // 参数说明：zh: ZooKeeper 连接句柄，type: 事件类型，state: 连接状态(ZOO_CONNECTED_STATE等)，path: 触发事件的路径，watcherCtx: 用户定义的上下文数据(this指针)。
        static void globalWatcher(zhandle_t *zh, int type, int state, const char* path, void *watcherCtx); 

        // 创建节点的函数，接受节点路径、数据和可选的标志参数，返回一个布尔值表示节点创建是否成功。
        bool createNode(const std::string& path, const std::string& data, int flags = 0); 
        
        // 递归创建父路径,确保路径存在，如果不存在则创建路径，返回一个布尔值表示路径是否存在或创建成功。
        bool ensurePath(const std::string& path); 

        //子节点变化的回调函数
        static void childrenWatcher(zhandle_t *zh, int type, int state, const char *path, void *watcherCtx);

    private:
        zhandle_t *zk_handle_;              // 这是与 ZooKeeper 服务器建立连接后的核心操作句柄(钥匙)，所有 ZooKeeper 操作（创建、删除、监听节点等）都需要通过它来执行。
        static const std::string ROOT_PATH; // 根路径:"/cookrpc" 定义了 ZooKeeper 中的根节点路径，也就是 /cookrpc，所有服务注册的节点都挂在这个根节点下。
        bool is_connected_;                 // 连接状态 标记当前客户端与 ZooKeeper 服务器的连接状态 
        bool is_reused_connection_ = false; // 标记是否复用连接（通过第二个构造函数传入的连接句柄）
};