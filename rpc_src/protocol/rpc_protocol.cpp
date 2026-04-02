#include "rpc_protocol.h"
#include "log_manager.h"
#include <cstring>

namespace cookrpc {

    const uint32_t RpcHeader::MAGIC = 0x12345678;

    // 将 RpcRequest 对象序列化为字符串
    bool RpcRequest::Serialize(std::string& out) const {
        try {
            // 1.计算消息体长度
            uint32_t body_size =  service_name_.size() + method_name_.size() + payload_.size() + 3 * sizeof(uint32_t); // 包括3个长度字段
            
            // 2.预分配空间
            out.resize(sizeof(RpcHeader) + body_size);

            // 3.填充消息头
            RpcHeader header;
            header.magic_number = RpcHeader::MAGIC;
            header.message_length = body_size;
            header.sequence_id = sequence_id_;
            std::memcpy(&out[0], &header, sizeof(RpcHeader));
            
            size_t pos = sizeof(RpcHeader); // 从消息体开始的位置

            // 4.写入service_name,用memcpy性能更好
            uint32_t len = service_name_.size();                
            std::memcpy(&out[pos], &len, sizeof(len));          // 写入长度
            pos += sizeof(len);                                 // 移动位置
            std::memcpy(&out[pos], service_name_.data(), len);  // 写入内容
            pos += len;                                         // 移动位置

            //5.写入method_name
            len = method_name_.size();
            std::memcpy(&out[pos], &len, sizeof(len));
            pos += sizeof(len);
            std::memcpy(&out[pos], method_name_.data(), len);
            pos += len;

            //6.写入payload
            len = payload_.size();
            std::memcpy(&out[pos], &len, sizeof(len));
            pos += sizeof(len);
            std::memcpy(&out[pos], payload_.data(), len);
            pos += len;

            return true;

        } catch (const std::exception& e) {
            LOG_ERROR("Failed to serialize RpcRequest: {} ", e.what());
            return false;

        }

    }


    // 从字符串反序列化为 RpcRequest 对象
    bool RpcRequest::Deserialize(const std::string& in) {
        try {
            // 检查头部长度
            if (in.size() < sizeof(RpcHeader)) {
                LOG_ERROR("Input data too short to contain RpcHeader");
                return false;
            }

            // 1.解析消息头
            RpcHeader header;
            std::memcpy(&header, in.data(), sizeof(RpcHeader));

            // 2.验证魔数
            if (header.magic_number != RpcHeader::MAGIC) {
                LOG_ERROR("Invalid magic number: {} != {}", header.magic_number, RpcHeader::MAGIC);
                return false;
            }

            // 3.验证消息长度
            if (in.size() < sizeof(RpcHeader) + header.message_length) {
                LOG_ERROR("Input data too short for declared message length: {} < {}", in.size(), sizeof(RpcHeader) + header.message_length);
                return false;
            }


            size_t pos = sizeof(RpcHeader); // 从消息体开始的位置

            // 4.读取service_name
            uint32_t len = 0;
            if (pos + sizeof(len) > in.size()) { // 先检查是否有足够的空间读取长度字段
                LOG_ERROR("Input data too short to read service_name length");
                return false;
            }
            std::memcpy(&len, &in[pos], sizeof(len));
            pos += sizeof(len);
            if (pos + len > in.size()) {  // 再检查是否有足够的空间读取内容
                LOG_ERROR("Input data too short to read service_name");
                return false;
            }
            service_name_.assign(&in[pos], len);
            pos += len;

            //5.读取method_name
            if (pos + sizeof(len) > in.size()) { 
                LOG_ERROR("Input data too short to read method_name length");
                return false;
            }
            std::memcpy(&len, &in[pos], sizeof(len));
            pos += sizeof(len);
            if (pos + len > in.size()) {
                LOG_ERROR("Input data too short to read method_name");
                return false;
            }
            method_name_.assign(&in[pos], len);
            pos += len;

            //6.读取payload
            if (pos + sizeof(len) > in.size()) {
                LOG_ERROR("Input data too short to read payload length");
                return false;
            }
            std::memcpy(&len, &in[pos], sizeof(len));
            pos += sizeof(len);
            if (pos + len > in.size()) {
                LOG_ERROR("Input data too short to read payload");
                return false;
            }
            payload_.assign(&in[pos], len);
            pos += len;

            sequence_id_ = header.sequence_id; // 设置序列号

            return true;

        } catch (const std::exception& e) {
            LOG_ERROR("Failed to deserialize RpcRequest: {}", e.what());
            return false;
        }
    }


    // 将 RpcResponse 对象序列化为二进制字符串
    bool RpcResponse::Serialize(std::string& out) const {
        try {
            // 1.计算消息体长度
            uint32_t body_size = result_data_.size() + error_message_.size() + sizeof(error_code_) + 3 * sizeof(uint32_t); // 包括3个长度字段
            
            // 2.预分配空间
            out.resize(sizeof(RpcHeader) + body_size);

            // 3.填充消息头
            RpcHeader header;
            header.magic_number = RpcHeader::MAGIC;
            header.message_length = body_size;
            header.sequence_id = sequence_id_;
            std::memcpy(&out[0], &header, sizeof(RpcHeader));
            
            size_t pos = sizeof(RpcHeader); // 从消息体开始的位置

            // 4.写入result_data
            uint32_t len = result_data_.size();                
            std::memcpy(&out[pos], &len, sizeof(len));          // 写入长度
            pos += sizeof(len);                                 // 移动位置
            std::memcpy(&out[pos], result_data_.data(), len);  // 写入内容
            pos += len;                                         // 移动位置

            //5.写入error_message
            len = error_message_.size();
            std::memcpy(&out[pos], &len, sizeof(len));
            pos += sizeof(len);
            std::memcpy(&out[pos], error_message_.data(), len);
            pos += len;

            //6.写入error_code
            std::memcpy(&out[pos], &error_code_, sizeof(error_code_));
            pos += sizeof(error_code_);

            // 7.写入 sequence_id
            std::memcpy(&out[pos], &sequence_id_, sizeof(sequence_id_));
            pos += sizeof(sequence_id_);

            return true;

        } catch (const std::exception& e) {
            LOG_ERROR("Failed to serialize RpcResponse: {}", e.what());
            return false;
        }

    }

    // 从二进制字符串反序列化为 RpcResponse 对象
    bool RpcResponse::Deserialize(const std::string& in) {
        try {
            // 检查头部长度
            if (in.size() < sizeof(RpcHeader)) {
                LOG_ERROR("Input data too short to contain RpcHeader");
                return false;
            }

            // 1.解析消息头
            RpcHeader header;
            std::memcpy(&header, in.data(), sizeof(RpcHeader));

            // 2.验证魔数
            if (header.magic_number != RpcHeader::MAGIC) {
                LOG_ERROR("Invalid magic number: {} != {}", header.magic_number, RpcHeader::MAGIC);
                return false;
            }

            // 3.验证消息长度
            if (in.size() < sizeof(RpcHeader) + header.message_length) {
                LOG_ERROR("Input data too short for declared message length: {} < {}", in.size(), sizeof(RpcHeader) + header.message_length);
                return false;
            }
            size_t pos = sizeof(RpcHeader); // 从消息体开始的位置

            // 4.读取result_data
            uint32_t len;
            std::memcpy(&len, &in[pos], sizeof(len));
            pos += sizeof(len);
            if (pos + len > in.size()) {
                LOG_ERROR("Input data too short to read result_data");
                return false;
            }
            result_data_.assign(&in[pos], len);
            pos += len;

            // 5.读取error_message
            std::memcpy(&len, &in[pos], sizeof(len));
            pos += sizeof(len);
            if (pos + len > in.size()) {
                LOG_ERROR("Input data too short to read error_message");
                return false;
            }
            error_message_.assign(&in[pos], len);
            pos += len;

            // 6.读取error_code
            if (pos + sizeof(error_code_) > in.size()) {
                LOG_ERROR("Input data too short to read error_code");
                return false;
            }
            std::memcpy(&error_code_, &in[pos], sizeof(error_code_));
            pos += sizeof(error_code_);

            // 7.读取sequence_id
            if (pos + sizeof(sequence_id_) > in.size()) {
                LOG_ERROR("Input data too short to read sequence_id");
                return false;
            }
            std::memcpy(&sequence_id_, &in[pos], sizeof(sequence_id_));
            pos += sizeof(sequence_id_);

            return true;

        } catch (const std::exception& e) {
            LOG_ERROR("Failed to deserialize RpcResponse: {}", e.what());
            return false;
        }
    }


} // namespace cookrpc