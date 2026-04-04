#include "connection.h"
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include "serializer_manager.h"
#include "aes_encrypt.h"
#include "zstd_conpress.h"

namespace cookrpc {

    // 构造函数实现
    Connection::Connection(int fd) : fd_(fd) {
        // 检查文件描述符是否有效
        if (fd_ < 0) {
            LOG_ERROR("Invalid socket file descriptor: {}", fd_);
            state_ = State::DISCONNECTED;
            return;
        }

        // 检查是否是套接字        
        int opt;
        socklen_t opt_len = sizeof(opt);
        if (getsockopt(fd_, SOL_SOCKET, SO_TYPE, &opt, &opt_len) < 0) {
            LOG_ERROR("File descriptor {} is not a socket: {}", fd_, strerror(errno));
            ::close(fd_);
            state_ = State::DISCONNECTED;
            return;
        }

        // 获取对端地址信息
        struct sockaddr_in peer_addr;
        socklen_t peer_len = sizeof(peer_addr);
        memset(&peer_addr, 0, sizeof(peer_addr)); // 清零，内存初始化
        
        if (getpeername(fd_, (struct sockaddr*)&peer_addr, &peer_len) == 0) {
            char ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &peer_addr.sin_addr, ip, sizeof(ip));  // 网络字节序 IP → 字符串 IP
            peer_addr_ = ip;
            peer_port_ = ntohs(peer_addr.sin_port);  // 网络字节序端口 → 主机字节序端口
            state_ = State::CONNECTED;

            LOG_INFO("New connection from {}:{}", peer_addr_, peer_port_);

        } else {
            LOG_ERROR("Failed to get peer name for fd {}: {}", fd_, strerror(errno));
            ::close(fd_);
            state_ = State::DISCONNECTED;
        }
    }


    bool  Connection::Read() {
        if (!isValid()) {
            LOG_ERROR("Attempt to read from invalid connection (fd: {})", fd_);
            return false;
        }

        char buffer[MAX_BUFFER_SIZE];
        // 循环读取，直到没有更多数据可读（非阻塞模式下）或发生错误
        while (true) {
            // 使用 recv 函数读取数据到缓冲区
            size_t bytes_read = ::recv(fd_, buffer, sizeof(buffer), 0);
            // 处理不同的返回值
            if (bytes_read > 0) {
                // 将读取到的数据追加到读缓冲区
                read_buffer_.insert(read_buffer_.end(), buffer, buffer + bytes_read);
                // 检查消息大小是否超过限制，防止恶意攻击
                if (read_buffer_.size() > MAX_MESSAGE_SIZE) {
                    LOG_ERROR("Received message exceeds maximum size ({} bytes)", read_buffer_.size());
                    HandleError();
                    return false;
                }

            } else if (bytes_read == 0) {
                // 对端关闭连接
                LOG_INFO("Peer closed connection (fd: {})", fd_);
                Close();
                return false;

            } else {
                // 处理错误
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    // 非阻塞模式下，没有更多数据可读，正常情况
                    break;
                } else if(errno == EINTR) {
                    // 读取被信号中断，继续尝试读取
                    continue;

                } else {
                    // 其他错误，记录日志并处理错误
                    LOG_ERROR("Error reading from socket (fd: {}): {}", fd_, strerror(errno));
                    HandleError();
                    return false;

                } else {
                    // 其他错误，记录日志并处理错误
                    LOG_ERROR("Error reading from socket (fd: {}): {}", fd_, strerror(errno));
                    HandleError();
                    return false;
                }
            }
        }
        return true;
    }

    // 带超时的读取数据实现
    bool Connection::ReadWithTimeout(int timeout_ms)
    {
        if (!isValid())
        {
            LOG_ERROR("Attempt to read from invalid connection (fd: {})", fd_);
            return false;
        }

        while (true) {
            // 使用 select 函数等待数据可读，设置超时时间
            fd_set read_fds;
            FD_ZERO(&read_fds);
            FD_SET(fd_, &read_fds);
            struct timeval timeout;
            timeout.tv_sec = timeout_ms / 1000;
            timeout.tv_usec = (timeout_ms % 1000) * 1000;
            int ret = select(fd_ + 1, &read_fds, nullptr, nullptr, &timeout);

            if (ret > 0) {
                // 数据可读，调用 Read 函数读取数据
                return Read();
            } else if (ret == 0) {
                // 超时，没有数据可读
                LOG_WARN("Read timeout on connection (fd: {}) after {} ms", fd_, timeout_ms);
                return false;
            } else {
                // select 出错，记录日志并处理错误
                LOG_ERROR("Error in select for reading (fd: {}): {}", fd_, strerror(errno));
                HandleError();
                return false;
            }
        }
    }


    // 处理接收到的消息(解析协议、解密、解压、发序列化)
    bool Connection::ProcessMessage() {
        // 1.检查读缓冲区是否有完整消息（根据协议定义的消息边界）
        if (read_buffer_.size() >= sizeof(RpcHeader)) { //消息头
            try {
                std::string encrypted_data(read_buffer_.begin(), read_buffer_.end());
                if (encrypted_data.empty()) {
                    LOG_ERROR("Received empty message from peer {}:{}", peer_addr_, peer_port_);
                    return false;
                }

                // 2.解密消息（如果协议定义了加密）
                std::string decrypted_data;
                if (!AesEncrypt::getInstance().Decrypt(encrypted_data, decrypted_data)) {
                    LOG_ERROR("Failed to decrypt message from peer {}:{}", peer_addr_, peer_port_);
                    return false;
                }

                // 检查解密后的数据
                if (decrypted_data.empty()) {
                    LOG_ERROR("Decrypted message is empty from peer {}:{}", peer_addr_, peer_port_);
                    return false;
                }

                // 3.解压消息
                std::string decompressed_data;
                if (!ZstdCompress::Decompress(decrypted_data, decompressed_data)) {
                    LOG_ERROR("Failed to decompress message from peer {}:{}", peer_addr_, peer_port_);
                    return false;
                }

                // 检查解压后的数据
                if (decompressed_data.size() < sizeof(RpcHeader)) {
                    LOG_ERROR("Decompressed message is too short from peer {}:{}", peer_addr_, peer_port_);
                    return true; // 可能是部分消息，等待更多数据
                }

                // 4.反序列化消息
                RpcRequest request;
                if (!request.Deserialize(decompressed_data)) {
                    LOG_ERROR("Failed to deserialize message from peer {}:{}", peer_addr_, peer_port_);
                    return false;
                }

                // 5.处理消息（调用回调函数或直接处理）
                HandleMessage(request);

                // 6.从读缓冲区移除已处理的消息数据
                read_buffer_.clear();

            } catch (const std::exception& e) {
                LOG_ERROR("Exception while processing message from peer {}:{}: {}", peer_addr_, peer_port_, e.what());
                return false;
            } 
        }

        return true;
    }


    // 处理消息的具体实现(处理解析后的消息)
    void Connection::HandleMessage(const RpcRequest& request) {
        if (!message_callback_) {
            LOG_WARN("No message callback set for connection (fd: {})", fd_);
            return;
        }
        // 调用消息回调函数，传递当前连接和解析后的请求对象
        try {
            message_callback_(shared_from_this(), request);

        } catch (const std::exception& e) {
            LOG_ERROR("Exception in message callback for connection (fd: {}): {}", fd_, e.what());

        } catch (...) {
            LOG_ERROR("Unknown exception in message callback for connection (fd: {})", fd_);

        }
    }


    // 写入数据
    bool Connection::Write(const RpcResponse& response) {
        if (!isValid()) {
            LOG_ERROR("Attempt to write to invalid connection (fd: {})", fd_);
            return false;
        }

        try {
            // 1.序列化响应对象
            std::string serialized_data;
            if (!response.Serialize(serialized_data)) {
                LOG_ERROR("Failed to serialize response for peer {}:{}", peer_addr_, peer_port_);
                return false;
            }

            // 2.压缩数据
            std::string compressed_data;
            if (!ZstdCompress::Compress(serialized_data, compressed_data)) {
                LOG_ERROR("Failed to compress response for peer {}:{}", peer_addr_, peer_port_);
                return false;
            }

            // 3.加密数据
            std::string encrypted_data;
            if (!AesEncrypt::getInstance().Encrypt(compressed_data, encrypted_data)) {
                LOG_ERROR("Failed to encrypt response for peer {}:{}", peer_addr_, peer_port_);
                return false;
            }

            // 4.将加密后的数据写入写缓冲区
            write_buffer_.insert(write_buffer_.end(), encrypted_data.begin(), encrypted_data.end());

            // 5.发送缓冲区中的数据
            return SendInBuffer();

        } catch (const std::exception& e) {
            LOG_ERROR("Exception while writing response to peer {}:{}: {}", peer_addr_, peer_port_, e.what());
            return false;

        } catch (...) {
            LOG_ERROR("Unknown exception while writing response to peer {}:{}", peer_addr_, peer_port_);
            return false;
        }
    }

    // 发送缓冲区中的数据实现
    bool Connection::SendInBuffer() {
        if (write_buffer_.empty()) {
            return true; // 没有数据需要发送
        }

        is_writing_ = true; // 标记正在写数据

        // 循环发送，直到缓冲区中的数据全部发送出去
        size_t total_bytes_sent = 0;
        while (total_bytes_sent < write_buffer_.size()) {
            ssize_t bytes_sent = ::send(fd_, write_buffer_.data() + total_bytes_sent, write_buffer_.size() - total_bytes_sent, 0);
            if (bytes_sent > 0) {
                // 成功发送了一部分数据，更新已发送字节数
                total_bytes_sent += bytes_sent;

            } else if (bytes_sent == 0) {
                // 对端关闭连接
                LOG_INFO("Peer closed connection while sending (fd: {})", fd_);
                Close();
                return false;

            } else {
                // 处理错误
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    // 非阻塞模式下，发送缓冲区满，稍后重试
                    continue;

                } else if(errno == EINTR) {
                    // 发送被信号中断，继续尝试发送
                    continue;

                } else {
                    // 其他错误，记录日志并处理错误
                    LOG_ERROR("Error sending data to peer {}:{}: {}", peer_addr_, peer_port_, strerror(errno));
                    HandleError();
                    return false;
                }
            }
        }
        is_writing_ = false; // 标记写操作完成
        write_buffer_.clear(); // 清空写缓冲区
        return true;
    }


    // 处理错误实现
    void Connection::HandleError() {
        LOG_ERROR("Handling error for connection (fd: {}, peer: {}:{})", fd_, peer_addr_, peer_port_);
        Close();
    }


    // 连接关闭函数实现
    void Connection::Close() {
        if (state_ == State::DISCONNECTED) {
            return; // 已经断开，无需重复关闭
        }

        state_ = State::DISCONNECTING; // 标记正在断开

        if (fd_ > 0) {
            LOG_INFO("Connection to fd: {}, peer: {}:{} closed", fd_, peer_addr_, peer_port_);
            ::close(fd_);
            fd_ = -1;
        }

        state_ = State::DISCONNECTED;
    
        read_buffer_.clear();
        write_buffer_.clear();

        if (close_callback_) {
            close_callback_(shared_from_this());
        }
    
    }

    Connection::~Connection() {
        try {
            Close();
        } catch(const std::exception& e) {
            LOG_ERROR("Exception in Connection destructor: {}", e.what());
        } catch(...) {
            LOG_ERROR("Unknown exception in Connection destructor");
        }
    }


} // namespace cookrpc