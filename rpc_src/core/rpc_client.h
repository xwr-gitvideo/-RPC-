#pragma once 

#include <string>
#include <memory>
#include <atomic>
#include <mutex>
#include <future>
#include <netinet/in.h>
#include "connection.h"
#include "rpc_protocol.h"
#include "connection_manager.h"
#include "service_manager.h"
#include "serializer_manager.h"
#include "serializer/serializer_manager.h"
#include "error_code.h"
#include "log_manager.h"
#include "zk_conn_handler.h"
#include "rpc_client_config.h"
#include "zstd_compress.h"
#include "aes_encrypt.h"


namespace cookrpc {

    class RpcClient {
    public:
        // 定义响应回调函数类型
        using ResponseCallback = std::function<void(const std::string&, bool)>;

        // 构造函数，接受配置文件路径参数
        explicit RpcClient(const std::string& config_path = "../config/rpc_client.json");

        // 析构函数
        ~RpcClient();

        // 同步调用
        template <typename Response, typename Request>
        bool Call(const std::string& service_name,
            const std::string& method_name,
            const Request& request,
            SerializerType serializer_type,
            Response& response);

        // 异步调用
        template <typename Response, typename Request>
        std::future<Response> AsyncCall(const std::string& service_name,
            const std::string& method_name,
            const Request& requset,
            SerializerType serializer_type);

        // 准备请求数据，序列化、压缩、加密
        template <typename Request>
        bool prepareAndSerializeRequest(const std::string& service_name,
            const std::string& method_name,
            const Request& request,
            SerializerType serialize_type,
            std::string& encrypted_data);

        // 发送请求数据并等待响应
        bool sendAndReceiveResponse(const std::string& encrypted_data);

        // 处理响应数据，解密、解压、反序列化
        template <typename Response>
        bool processResponse(Response& response, SerializerType serialize_type);


        // 连接服务器，建立RPC连接 
        bool Connect();

        // 断开连接，清理资源
        void Disconnect();

        // 连接重试机制，尝试重新连接服务器
        bool Reconnect();

        // 检查连接状态
        bool IsConnected() const { return is_connected_; }

        // 获取服务器地址（IP:端口）
        std::string GetServerAddress(const std::string& zk_namespace) const;

        // 禁止拷贝和赋值
        RpcClient(const RpcClient&) = delete;
        RpcClient& operator=(const RpcClient&) = delete;


    private:
        // 加载配置文件
        bool loadConfig(const std::string& config_path);

        // 初始化套接字，创建连接
        bool initSocket(int& fd);

        // 验证服务器信息（IP、端口、套接字文件描述符）
        bool validateServerInfo(const std::string& ip, int port, int fd);

        // 尝试连接服务器，支持重试机制
        bool tryConnect(int socket_fd, const struct sockaddr_in& server_addr, int retry_count);

        // 等待连接建立，支持重试机制
        bool waitForConnection(int fd, int retry_count);

        // 生成唯一的请求序列号
        uint64_t GenerateSequenceId();

        // 检查当前连接状态，必要时进行重连
        bool CheckConnection();


    private:
        std::shared_ptr<Connection> connection_;  // 与服务器的连接对象
        std::atomic<uint64_t> sequence_id_{ 0 };    // 用于生成唯一的请求序列号
        std::atomic<bool> is_connected_{ false };   // 连接状态标志
        std::mutex mutex_;                        // 保护连接对象的互斥锁

        int socket_fd_{ -1 };                       // 套接字文件描述符
        int retry_times_{ 3 };                      // 连接重试次数
        int timeout_ms_{ 5000 };                    // 连接超时时间（毫秒）
        std::string zk_namespace_;                // ZooKeeper命名空间 
    };



    // 同步调用RPC方法实现
    template <typename Response, typename Request>
    bool RpcClient::Call(const std::string& service_name,
        const std::string& method_name,
        const Request& request,
        SerializerType serializer_type,
        Response& response) {
        try {
            std::lock_guard<std::mutex> lock(mutex_);

            if (!CheckConnection()) {
                LOG_ERROR("RPC call failed: not connected to server");
                return false;
            }

            std::string encrypted_data;
            // 1.准备请求数据，序列化、压缩、加密
            if (!prepareAndSerializeRequest(service_name, method_name, request, serializer_type, encrypted_data)) {
                LOG_ERROR("Failed to prepare and serialize request");
                return false;
            }

            // 2.发送请求数据并等待响应
            if (!sendAndReceiveResponse(encrypted_data)) {
                LOG_ERROR("Failed to send and receive response");
                return false;
            }

            // 3.处理响应数据，解密、解压、反序列化
            if (!processResponse(response, serializer_type)) {
                LOG_ERROR("Failed to process response");
                return false;
            }

            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Exception in RPC call: {}", e.what());
            return false;
        }
    }

    // 异步调用RPC方法实现
    template <typename Response, typename Request>
    std::future<Response> RpcClient::AsyncCall(const std::string& service_name,
        const std::string& method_name,
        const Request& request,
        SerializerType serializer_type) {
        return std::async(std::launch::async, [this, service_name, method_name, request, serializer_type]() {
            Response response;
            if (!Call(service_name, method_name, request, serializer_type, response)) {
                throw std::runtime_error("Async RPC call failed");
            }
            return response;
            });
    }

    // 准备请求数据，序列化、压缩、加密
    template <typename Request>
    bool RpcClient::prepareAndSerializeRequest(const std::string& service_name,
        const std::string& method_name,
        const Request& request,
        SerializerType serializer_type,
        std::string& encrypted_data) {
        // 1.序列化请求数据
        std::string user_serialized_data = SerializerManager::serialize(request, serializer_type);
        if (user_serialized_data.empty()) {
            LOG_ERROR("Failed to serialize request for service: {}, method: {}", service_name, method_name);
            return false;
        }

        // 2.创建和序列化请求
        RpcRequest rpc_request;
        rpc_request.setServiceName(service_name);
        rpc_request.setMethodName(method_name);
        rpc_request.setSequenceId(this->GenerateSequenceId());
        rpc_request.setPayload(user_serialized_data);

        std::string serialized_data;
        if (!rpc_request.Serialize(serialized_data)) {
            LOG_ERROR("Failed to serialize RpcRequest for service: {}, method: {}", service_name, method_name);
            return false;
        }

        // 3.压缩数据
        std::string compressed_data;
        if (!ZstdCompress::getInstance().CompressString(serialized_data, compressed_data)) {
            LOG_ERROR("Failed to compress request data for service: {}, method: {}", service_name, method_name);
            return false;
        }

        // 4.加密数据
        if (!AesEncrypt::getInstance().Encrypt(compressed_data, encrypted_data)) {
            LOG_ERROR("Failed to encrypt request data for service: {}, method: {}", service_name, method_name);
            return false;
        }

        return true;
    }


    // 处理响应数据，解密、解压、反序列化
    template <typename Response>
    bool RpcClient::processResponse(Response& response, SerializerType serializer_type) {
        // 等待并读取响应数据
        if (!connection_->ReadWithTimeout(timeout_ms_)) {
            LOG_ERROR("Failed to read response data within timeout");
            return false;
        }

        // 获取读取到的原始数据
        std::string raw_response_data = connection_->GetReadBufferData();
        if (raw_response_data.empty()) {
            LOG_ERROR("No response data received");
            return false;
        }

        // 解密响应数据
        std::string decrypted_data;
        if (!AesEncrypt::getInstance().Decrypt(raw_response_data, decrypted_data)) {
            LOG_ERROR("Failed to decrypt response data");
            return false;
        }

        // 解压缩响应数据  
        std::string decompressed_data;
        if (!ZstdCompress::getInstance().DecompressString(decrypted_data, decompressed_data)) {
            LOG_ERROR("Failed to decompress response data");
            return false;
        }

        // 反序列化RPC响应
        RpcResponse rpc_response;
        if (!rpc_response.Deserialize(decompressed_data)) {
            LOG_ERROR("Failed to deserialize RPC response");
            return false;
        }

        // 检查RPC调用是否成功
        if (rpc_response.getErrorCode() != static_cast<uint32_t>(ErrorCode::SUCCESS)) {
            LOG_ERROR("RPC call failed: {} (code: {})",
                rpc_response.getErrorMessage(),
                rpc_response.getErrorCode());
            return false;
        }

        // 反序列化用户响应数据
        std::string result_data = rpc_response.getResultData();
        if (!SerializerManager::deserialize(result_data, response, serializer_type)) {
            LOG_ERROR("Failed to deserialize user response data");
            return false;
        }

        CLIENT_INFO("Successfully processed response");
        return true;

    }


} // namespace cookrpc