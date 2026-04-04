#pragma once

#include "log_manager.h"
#include "rpc_server_config.h"
#include <string>
#include <memory>

namespace cookrpc {

    class CreateSocket {
    public:
        // 静态工厂方法(使用参数)
        static std::shared_ptr<CreateSocket> Create( 
            const std::string &servers_name_prefix, 
            const std::string &servers_ip,
            uint16_t servers_port,
            int servers_max_connections,
            int socket_timeout_ms
        );

        // 静态工厂方法(使用配置对象)
        static std::shared_ptr<CreateSocket> Create(const RpcServerConfig &config);

        // 获取服务器套接字文件描述符
        int GetFd() const { return fd_; }
        // 获取ip
        std::string GetIp() const { return servers_ip_; }
        // 获取端口
        uint16_t GetPort() const { return servers_port_; }

        // 接受客户端连接，返回新的套接字文件描述符
        int Accept();

        //析构函数
        ~CreateSocket();


    private:
        // 初始化服务器套接字（核心实现）
        bool Init();

        // 设置服务器套接字选项
        bool SetServerSocketOptions();

        // 设置客户端套接字选项
        bool SetClientSocketOptions(int client_fd);

        //构造函数
        CreateSocket(const std::string &servers_name_prefix, const std::string &servers_ip, uint16_t servers_port, int servers_max_connections, int socket_timeout_ms);
        CreateSocket(const RpcServerConfig &config);


    private:
        int fd_;                           // 服务器套接字文件描述符
        bool is_init_;                     // 是否已初始化
        std::string servers_name_prefix_;  // 服务器名称前缀（用于注册中心服务命名）
        std::string servers_ip_;           // 服务器IP地址
        uint16_t servers_port_;            // 服务器端口
        int servers_max_connections_;      // 服务器最大连接数
        int socket_timeout_ms_;            // 服务器套接字超时时间（毫秒）
    };

} // namespace cookrpc