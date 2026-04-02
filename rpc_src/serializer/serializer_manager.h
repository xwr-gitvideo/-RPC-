#pragma once

#include "json_serializer.h"
#include "protobuf_serializer.h"
#include "log_manager.h"

namespace cookrpc {

    // 序列化器管理类，用来指定使用那种序列化格式
    enum class SerializerType {
        JSON,     // JSON 格式
        PROTOBUF  // Protobuf 格式
    }; 
    
    
    class SerializerManager {
    public:
        // 序列化函数，接受数据和序列化类型作为参数，根据序列化类型调用相应的序列化器实例进行序列化
        template <typename T>
        static std::string serialize(const T& data, SerializerType type) {
            try {
                switch(type) {
                    case SerializerType::JSON:
                        // 编译时检查：是否为 JSON 可序列化类型
                        if constexpr (std::is_convertible_v<T, nlohmann::json>) {
                            return serialize_json(data);

                        } else {
                            LOG_ERROR("Type is not JSON serializable");
                            return "";
                        }
                    
                    case SerializerType::PROTOBUF:
                        // 编译时检查：是否为 Protobuf 可序列化类型
                        if constexpr (std::is_base_of_v<google::protobuf::Message, T>) {
                            return serialize_protobuf(data);

                        } else {
                            LOG_ERROR("Type is not Protobuf serializable");
                            return "";
                        }
                
                    default:
                        LOG_ERROR("Unsupported serializer type");
                        return "";
                }
                
            } catch(const std::exception& e) {
                LOG_ERROR("Serialization error: {}", e.what());
                return "";
            }
        }

        // 反序列化函数，接受字符串、输出数据和序列化类型作为参数，根据序列化类型调用相应的反序列化器实例进行反序列化
        template <typename T>
        static bool deserialize(const std::string& buffer, T& data, SerializerType type) {
            try {
                switch(type) {
                    case SerializerType::JSON:
                        // 编译时检查：是否为 JSON 可反序列化类型
                        if constexpr (std::is_convertible_v<T, nlohmann::json>) {
                            return deserialize_json(buffer, data);  

                        } else {
                            LOG_ERROR("Type is not JSON deserializable");
                            return false;
                        }

                    case SerializerType::PROTOBUF:
                        // 编译时检查：是否为 Protobuf 可反序列化类型
                        if constexpr (std::is_base_of_v<google::protobuf::Message, T>) {
                            return deserialize_protobuf(buffer, data);

                        } else {
                            LOG_ERROR("Type is not Protobuf deserializable");
                            return false;
                        }

                    default:
                        LOG_ERROR("Unsupported serializer type");
                        return false;
                }  

            } catch(const std::exception& e) {
                LOG_ERROR("Deserialization error: {}", e.what());
                return false;
            }
        }

    private:
        // Protobuf 序列化器实例
        template <typename T>
        static std::string serialize_protobuf(const T& data) {
            return ProtobufSerializer::serialize(data);
        }

        // Protobuf 反序列化器实例
        template <typename T>
        static bool deserialize_protobuf(const std::string& buffer, T& data) {
            return ProtobufSerializer::deserialize(buffer, data);
        }

        // JSON 序列化器实例
        template <typename T>
        static std::string serialize_json(const T& data) {
            return JSONSerializer::serialize(data);
        }

        // JSON 反序列化器实例
        template <typename T>
        static bool deserialize_json(const std::string& buffer, T& data) {
            return JSONSerializer::deserialize(buffer, data);
        }
    };


} // namespace cookrpc