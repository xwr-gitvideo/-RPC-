#include "create_socket.h"
#include <sys/socket.h>
#include <unisted.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <cstring>
#include <errno.h>
#include <netinet/in.h>
#include <netinet/tcp.h>

// macOS 兼容性处理
#ifdef __APPLE__
#include <sys/types.h>
#include <sys/event.h>
#include <sys/time.h>
#ifdef SOL_TCP
#define SOL_TCP IPPROTO_TCP
#endif
#endif

namespace cookrpc {

    // 构造函数实现
    CreateSocket::CreateSocket(
        const std::string &servers_name_prefix, 
        const std::string &servers_ip, 
        uint16_t servers_port, 
        int servers_max_connections, 
        int socket_timeout_ms) 
        : fd_(-1), is_init_(false), servers_name_prefix_(servers_name_prefix), 
          servers_ip_(servers_ip), servers_port_(servers_port), 
          servers_max_connections_(servers_max_connections), socket_timeout_ms_(socket_timeout_ms) {
    }
    

    // 构造函数实现(使用配置对象)
    CreateSocket::CreateSocket(const RpcServerConfig &config) 
        : CreateSocket(config.GetServersNamePrefix(), config.GetServersIp(), 
                       config.GetServersPort(), config.GetMaxConnections(), 
                       config.GetTimeout()) {
    }


    // 静态工厂方法实现（使用参数）
    std::shared_ptr<CreateSocket> CreateSocket::Create(
        const std::string &servers_name_prefix, 
        const std::string &servers_ip,
        uint16_t servers_port,
        int servers_max_connections,
        int socket_timeout_ms ) {
        
        // 创建 CreateSocket 实例
        auto socket_ptr = std::make_shared<CreateSocket>(
            servers_name_prefix, servers_ip,
            servers_port, servers_max_connections,
            socket_timeout_ms 
        );

        // 初始化服务器套接字
        if (!socket_ptr->Init()) {
            LOG_ERROR("Failed to initialize server socket");
            return nullptr;
        }

        return socket_ptr;
    }


    // 静态工厂方法实现(使用配置对象)
    std::shared_ptr<CreateSocket> CreateSocket::Create(const RpcServerConfig& config) {
        // 创建 CreateSocket 实例
        auto socket_ptr = std::make_shared<CreateSocket>(config);
        // 初始化服务器套接字
        if (!socket_ptr->Init()) {
            LOG_ERROR("Failed to initialize server socket with config");
            return nullptr;
        }

        return socket_ptr;
    }


    // 初始化服务器套接字(核心实现)
    bool CreateSocket::Init() {
        // 1. 创建套接字
        fd_  =::socket(AF_INET, SOCK_STREAM, 0);
        if (fd_ < 0) {
            LOG_ERROR("socket creation failed: " + std::string(strerror(errno)));
            return false;
        }

        LOG_INFO("Server socket created successfully, fd: {}" , fd_);

        // 2. 设置服务器套接字选项
        if (!setServerSocketOptions()) {
            LOG_ERROR("Failed to set server socket options");
            ::close(fd_);
            fd_ = -1;
            return false;
        }

        // 3. 绑定套接字到指定IP和端口
        struct sockaddr_in server_addr;
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(servers_port_);

        // 处理特殊IP地址
        if (servers_ip_.empty() || servers_ip_ == "0.0.0.0") {
            server_addr.sin_addr.s_addr = INADDR_ANY;

        // 将服务器IP地址转换为网络字节序
        } else if (inet_pton(AF_INET, servers_ip_.c_str(), &server_addr.sin_addr) <= 0) {
            LOG_ERROR("Invalid server IP address: " + servers_ip_);
            ::close(fd_);
            fd_ = -1;
            return false;
        }
        
        // 绑定套接字
        if (::bind(fd_, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            LOG_ERROR("socket bind failed: " + std::string(strerror(errno)));
            ::close(fd_);
            fd_ = -1;
            return false;
        }

        LOG_INFO("Server socket bound to {}:{}", servers_ip_, servers_port_);

        // 4. 开始监听
        if (::listen(fd_, servers_max_connections_) < 0) {
            LOG_ERROR("socket listen failed: " + std::string(strerror(errno)));
            ::close(fd_);
            fd_ = -1;
            return false;
        }

        LOG_INFO("Server socket is listening on {}:{}, max connections: {}", servers_ip_, servers_port_, servers_max_connections_);

        is_init_ = true;  // 标记初始化成功

        return true;
    }


    // 接受客户端连接
    int CreateSocket::Accept() {
        if (!is_init_) {
            LOG_ERROR("Server socket is not initialized");
            return -1;
        }

        // 客户端地址结构
        struct sockaddr_in client_addr; 
        socklen_t client_len = sizeof(client_addr);
        memset(&client_addr, 0, sizeof(client_addr)); // 清零，内存初始化

        // 接受客户端连接
        int client_fd = ::accept(fd_, (struct sockaddr*)&client_addr, &client_len);

        if (client_fd < 0) {
            // EAGAIN / EWOULDBLOCK 表示非阻塞模式下，当前没有新连接，是正常情况
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                LOG_WARN("No pending connections to accept");
                return -1;
            } else {
                LOG_ERROR("Failed to accept client connection: {}", strerror(errno));
                return -1;
            }
        }

        // 设置客户端套接字选项
        if (!setClientSocketOptions(client_fd)) {
            LOG_ERROR("Failed to set client socket options for fd: {}", client_fd);
            ::close(client_fd);
            return -1;
        }

        return client_fd;
    }


    // 设置服务器套接字选项
    bool CreateSocket::SetServerSocketOptions() {
        // 1.设置地址复用(防止服务器重启时端口被占用)
        int opt = 1;
        if (::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
            LOG_WARN("Failed to set SO_REUSEADDR option: {}", strerror(errno));
        }

        // 2.设置端口复用
        if (::setsockopt(fd_, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt)) < 0) {
            LOG_WARN("Failed to set SO_REUSEPORT option: {}", strerror(errno));
        }

        // 3.设置非阻塞模式
        // 获取当前套接字标志
        int flags = fcntl(fd_, F_GETFL, 0);
        if (flags < 0) {
            LOG_ERROR("Failed to get socket flags: {}", strerror(errno));
            return false;
        }

        // 设置非阻塞标志
        if (::fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
            LOG_ERROR("Failed to set non-blocking mode: {}", strerror(errno));
            return false;
        }

        return true;
    }


    // 设置客户端套接字选项
    bool CreateSocket::SetClientSocketOptions(int client_fd) {
        // 1.设置非阻塞模式
        int flags = fcntl(client_fd, F_GETFL, 0);
        if (flags < 0) {
            LOG_ERROR("Failed to get client socket flags: {}", strerror(errno));
            return false;
        }

        if (::fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
            LOG_ERROR("Failed to set client socket non-blocking mode: {}", strerror(errno));
            return false;
        }

        // 2.设置 TCP_NODELAY 选项，禁用 Nagle 算法，减少延迟
        int opt = 1;
        if (::setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt)) < 0) {
            LOG_WARN("Failed to set TCP_NODELAY option: {}", strerror(errno));
        }

        // 3.设置 SO_KEEPALIVE 选项，启用 TCP keepalive 功能（保活），检测死连接
        if (::setsockopt(client_fd, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt)) < 0) {
            LOG_WARN("Failed to set SO_KEEPALIVE option: {}", strerror(errno));
        }

        return true;
    }


    // 析构函数实现
    CreateSocket::~CreateSocket() {
        if (fd_ > 0) {
            ::close(fd_);
            fd_ = -1;
        }
    }
    

} // namespace cookrpc