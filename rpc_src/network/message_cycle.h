#pragma once

#include <unordered_map>
#include <set>
#include <memory>
#include <future>
#include <atomic>
#include <pthread.h>
#include "connection.h"
#include "connection_manager.h"
#include "log_manager.h"
#include "rpc_protocol.h"
#include "service_manager.h"
#include "error_code.h"
#include "thread_pool_singleton.h"
#include <netinet/tcp.h>

// 系统相关的头文件
#ifdef __APPLE__
#include <sys/event.h>
#include <sys/types.h>
#include <sys/time.h>
#else
#include <sys/epoll.h>
#endif

namespace cookrpc {

    class MessageCycle {
    public:
        // 构造函数和析构函数
        MessageCycle(ConnectionManager* connection_manager);
        virtual ~MessageCycle();
        
        // 添加监听文件描述符
        bool AddListenFd(int fd);

        // 移除监听文件描述符
        bool RemoveListenFd(int fd);

        // 消息循环主函数，处理事件循环和消息分发
        void Loop();

        // 停止消息循环
        void Stop();

        // 处理RPC请求的函数，解析请求消息、调用服务处理请求并发送响应(同步版本)
        void HandleRpcRequest(const std::shared_ptr<Connection>& conn, const RpcRequest& request);

        // 处理RPC请求的异步版本，使用线程池执行RPC请求处理逻辑，避免阻塞事件循环线程
        void HandleRpcRequestAsync(const std::shared_ptr<Connection>& conn, const RpcRequest& request);

        // 获取当前监听的文件描述符数量
        size_t GetListenFdCount() const;

    private:
        //平台相关的事件处理函数
#ifdef __APPLE__
        void HandleKqueueEvects(struct kevent* events, int nfds);
#else
        void HandleEpollEvents(struct epoll_event* events, int nfds);
#endif


        // 处理新连接的函数，接受新连接并将其添加到事件循环中
        void HandleNewConnection(int fd);
        // 处理客户端数据的函数，接收数据、解析消息、调用服务处理请求等
        void HandleClientData(int fd);
        // 处理连接关闭的函数，清理资源并从事件循环中移除连接
        void RemoveConnection(int fd);


        // 移除无效文件描述符的函数，处理异常情况，如客户端异常断开连接等
        void RemoveInvalidFileDescriptor(int fd);

        // 检查文件描述符是否有效的函数，确保在事件循环中处理的文件描述符是有效的套接字
        bool IsValidFileDescriptor(int fd);

        // 验证RPC请求的函数，检查请求的合法性和有效性，如服务名称、方法名称、参数格式等
        bool ValidateRequest(const RpcRequest& request);


        // 发送RPC成功响应的函数，根据处理结果构造响应消息并发送给客户端,参数：conn: 当前连接对象，sequence_id: 请求的序列号，用于匹配请求和响应，result: 处理结果的字符串表示
        void SendSuccessResponse(const std::shared_ptr<Connection>& conn, uint64_t sequence_id, const std::string& result);

        // 发送RPC错误响应的函数，根据错误码和错误消息构造响应消息并发送给客户端,参数：conn: 当前连接对象，sequence_id: 请求的序列号，用于匹配请求和响应，error_code: 错误码，error_message: 错误消息的字符串表示
        void SendErrorResponse(const std::shared_ptr<Connection>& conn, uint64_t sequence_id, ErrorCode error_code, const std::string& error_message);

        // 发送RPC响应的通用函数，根据处理结果构造响应消息并发送给客户端,参数：conn: 当前连接对象，response: RpcResponse对象，response_type: 响应类型字符串（如"success"或"error"）
        void SendResponse(const std::shared_ptr<Connection>& conn, const RpcResponse& response, const std::string& response_type);

        // 处理RPC请求的函数，解析请求消息、调用服务处理请求并发送响应(同步版本)
        void HandleRpcRequestSync(const std::shared_ptr<Connection>& conn, const RpcRequest& request);


    private:
        pthread_t thread_id_; // 线程ID
        std::atomic<bool> running_; // 线程运行状态
        std::set<int> listen_fds_; // 监听的文件描述符集合
        mutable std::mutex mutex_; // 保护listen_fds_的互斥锁

        ConnectionManager* connection_manager_; // 连接管理器指针

        static const int MAX_EVENTS = 1024; // 最大事件数量


        // 平台相关的事件循环文件描述符
#ifdef __APPLE__
        int kqueue_fd_; // kqueue文件描述符
#else
        int epoll_fd_; // epoll文件描述符
#endif


    };

} // namespace cookrpc