#pragma once

#include <string>
#include <stdint.h>
#include "serializer_manager.h"

namespace cookrpc {

    struct RpcHeader {
        uint32_t magic_number;       // 魔数，用于验证消息格式
        uint32_t message_length;     // 消息体长度
        uint32_t sequence_id;        // 消息序列号，用于请求响应匹配

        static const uint32_t MAGIC; // 定义魔数常量
    };

    // RPC 消息基类
    class RpcMessage {
    public:
        // 析构函数
        virtual ~RpcMessage() = default;

        // 纯虚函数：序列化消息到字符串
        virtual bool Serialize(std::string& out) const = 0;

        //纯虚函数：从字符串反序列化消息
        virtual bool Deserialize(const string& in) = 0;

        // 获取序列号
        uint32_t getSequenceId() const {return sequence_id_;}

        // 设置序列号
        void setSequenceId(uint32_t sequence_id) {sequence_id_ = sequence_id;}

    protected:
        uint32_t sequence_id_;  // 消息序列号
    };


    // RPC 请求消息类
    class RpcRequest : public RpcMessage {
    public:
        //setter 方法
        void setServiceName(const std::string& service_name) { service_name_ = service_name; }
        void setMethodName(const std::string& method_name) { method_name_ = method_name; }
        void setPayload(const std::string& payload) { payload_ = payload; }

        //getter 方法
        std::string getServiceName() const { return service_name_; }
        std::string getMethodName() const { return method_name_; }
        std::string getPayload() const { return payload_; }
        uint32_t getSequenceId() const { return sequence_id_; }

        // 实现序列化方法
        bool Serialize(std::string& out) const override;

        // 实现反序列化方法
        bool Deserialize(const std::string& in) override;

    private:
        std::string service_name_; // 服务名称
        std::string method_name_;  // 服务方法名称
        std::string payload_;      // 序列化后的参数数据
    };


    // RPC 响应消息类
    class RpcResponse : public RpcMessage {
    public:
        // setter 方法
        void setResultData(const std::string& result_data) { result_data_ = result_data; }
        void setErrorMessage(const std::string& error_message) { error_message_ = error_message; }
        void setErrorCode(uint32_t error_code) { error_code_ = error_code; }

        // getter 方法
        std::string getResultData() const { return result_data_; }
        std::string getErrorMessage() const { return error_message_; }
        uint32_t getErrorCode() const { return error_code_; }

        // 实现序列化方法
        bool Serialize(std::string& out) const override;

        // 实现反序列化方法
        bool Deserialize(const std::string& in) override;

    private:
        std::string result_data_;   // 序列化后的结果数据
        std::string error_message_; // 错误消息（如果有错误）
        uint32_t error_code_;       // 错误码(0表示成功，非0表示失败)
    };


} // namespace cookrpc