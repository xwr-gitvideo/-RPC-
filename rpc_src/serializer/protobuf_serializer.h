#pragma once

#include <string>
#include "message.pb.h"

namespace cookrpc {

    class ProtobufSerializer {
    public:

        // 将数据序列化为 Protobuf 二进制字符串
        template <typename T>
        static std::string serialize(const T& data) {
            try {
                // 将数据转换为 Protobuf 消息,调用 Protobuf 消息的 SerializeAsString 方法将消息序列化为字符串
                return data.SerializeAsString();
                
            } catch(const std::exception& e) {
                LOG_ERROR("Protobuf serialization error: {}", e.what());
                return "";
            }
        }

        // 将 Protobuf 二进制字符串反序列化为数据，返回值为 bool 类型表示是否成功
        template <typename T>
        static bool deserialize(const std::string& buffer, T& data) {
            try {
                // 创建一个新的 Protobuf 消息对象，并调用 ParseFromString 方法将字符串解析为 Protobuf 消息
                T new_data;
                if (!new_data.ParseFromString(buffer)) {
                    LOG_ERROR("Protobuf deserialization error: failed to parse buffer");
                    return false;
                }
                // 将解析成功的 Protobuf 消息赋值给输出参数
                data = new_data;
                return true;

            } catch(const std::exception& e) {
            LOG_ERROR("Protobuf deserialization error: {}", e.what());
            return false;
            }
        }

    };

} // namespace cookrpc