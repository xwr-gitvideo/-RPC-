#pragma once

#include <memory>
#include <unordered_map>
#include <mutex>
#include "connection.h"

namespace cookrpc {

    class ConnectionManager {
    public:
        static ConnectionManager& GetInstance() {
            static ConnectionManager instance;
            return instance;
        }

        // 添加连接
        void AddConnection(std::shared_ptr<Connection> connection); 

        // 移除连接
        void RemoveConnection(int fd);

        // 获取连接
        std::shared_ptr<Connection> GetConnection(int fd);

        // 获取当前连接数量
        size_t GetConnectionCount() const;

         // 关闭所有连接
        void CloseAllConnections();

        // 禁止拷贝和移动
        ConnectionManager(const ConnectionManager&) = delete;
        ConnectionManager& operator=(const ConnectionManager&) = delete;
        ConnectionManager(ConnectionManager&&) = delete;
        ConnectionManager& operator=(ConnectionManager&&) = delete;

        // 析构函数
        ~ConnectionManager();

    private:
        ConnectionManager() = default;

    private:
        std::unordered_map<int, std::shared_ptr<Connection>> connections_; // 连接映射，键为文件描述符
        mutable std::mutex mutex_; // 保护连接映射的互斥锁
        
    };

} // namespace cookrpc