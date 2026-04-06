#pragma once

#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <atomic>
#include "rpc_protocol.h"
#include "log_manager.h"

namespace cookrpc {

    class Connection : public std::enable_shared_from_this<Connection> {
    public:
        // 连接状态枚举
        enum class State {
            CONNECTED,      // 连接已建立
            DISCONNECTING,  // 连接正在断开
            DISCONNECTED    // 连接已断开
        };

        // 消息回调函数类型定义
        using MessageCallback = std::function<void(const std::shared_ptr<Connection>&, const RpcRequest& )>;

        // 连接关闭回调函数类型定义
        using CloseCallback = std::function<void(const std::shared_ptr<Connection>&)>;

        static const size_t MAX_MESSAGE_SIZE = 1024 * 1024; // 1MB最大消息大小
        static const size_t MAX_BUFFER_SIZE = 65535;        // 64KB缓冲区大小

        // 构造函数
        explicit Connection(int fd);

        // 析构函数
        ~Connection();

        // 读取数据
        bool Read();

        // 带超时的读取数据
        bool ReadWithTimeout(int timeout_ms);

        //读取缓冲区数据
        std::string GetReadBufferData() { 
            std::string data = std::string(read_buffer_.data(), read_buffer_.size()); 
            read_buffer_.clear(); // 读取后清空缓冲区
            return data;
        }

        // 写入数据
        bool Write(const std::string &data);
        bool Write(const RpcResponse &response);

        // 检查连接是否有效
        bool IsValid() const { return state_ == State::CONNECTED && fd_ > 0; }

        int GetFd() const { return fd_; }                       // 获取连接套接字文件描述符
        std::string GetPeerAddr() const { return peer_addr_; }  // 获取对端地址字符串
        uint16_t GetPeerPort() const { return peer_port_; }     // 获取对端端口
        State GetState() const { return state_; }               // 获取连接状态

        // 设置消息回调函数
        void SetMessageCallback(const MessageCallback& callback) { message_callback_ = callback; }
        // 设置连接关闭回调函数
        void SetCloseCallback(const CloseCallback& callback) { close_callback_ = callback; }

        // 处理接收到的消息(解析协议、解密、解压、发序列化)
        bool ProcessMessage();

        // 关闭连接
        void Close();


    private:
        // 处理消息的具体实现(处理解析后的消息)
        void HandleMessage(const RpcRequest& request);

        // 处理错误
        void HandleError();

        // 发送缓冲区中的数据
        bool SendInBuffer();

    private:
        int fd_;                          // 连接套接字文件描述符
        std::string peer_addr_ = "";      // 对端地址字符串（IP:端口）
        uint16_t peer_port_ = 0;          // 对端端口

        std::vector<char> read_buffer_;   // 读缓冲区
        std::vector<char> write_buffer_;  // 写缓冲区

        MessageCallback message_callback_ = nullptr;  // 消息回调函数
        CloseCallback close_callback_ = nullptr;      // 连接关闭回调函数

        State state_ = State::DISCONNECTED;  // 连接状态
        std::atomic<bool> is_writing_ = false; // 是否正在写数据

    };

} // namespace cookrpc