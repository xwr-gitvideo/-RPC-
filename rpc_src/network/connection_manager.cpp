#include "connection_manager.h"
#include "log_manager.h"

namespace cookrpc {

    // 添加连接实现
    void ConnectionManager::AddConnection(std::shared_ptr<Connection> connection) {
        if (!connection || !connection->IsValid()) {
            LOG_ERROR("Attempt to add invalid connection");
            return;     
        }

        // 检查连接是否存在
        std::lock_guard<std::mutex> lock(mutex_);
        if (connections_.find(connection->GetFd()) != connections_.end()) {
            LOG_WARN("Connection with fd {} already exists, skipping add", connection->GetFd());
            return;
        }

        connections_[connection->GetFd()] = connection;
    }

    // 移除连接实现
    void ConnectionManager::RemoveConnection(int fd) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(fd);
        if (it != connections_.end()) {
            connections_.erase(it);

        } else {
            LOG_WARN("Attempt to remove non-existent connection with fd {}", fd);
            return;
        }
    }

    // 获取连接实现
    std::shared_ptr<Connection> ConnectionManager::GetConnection(int fd) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(fd);
        if (it != connections_.end()) {
            return it->second;
        } else {
            LOG_WARN("Attempt to get non-existent connection with fd {}", fd);
            return nullptr;
        }
    }

    // 关闭所有连接实现
    void ConnectionManager::CloseAllConnections() {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& it : connections_) {
            if (it.second) {
                it.second->Close();
            }
        }
        connections_.clear();
    }

    // 获取当前连接数量实现
    size_t ConnectionManager::GetConnectionCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return connections_.size();
    }

    // 析构函数实现
    ConnectionManager::~ConnectionManager() {
        CloseAllConnections();
    }

} // namespace cookrpc