#pragma once

#include <string>
#include <nlohmann/json.hpp>
#include "log_manager.h"

namespace cookrpc {

    class JSONSerializer {
    public:

        // 将数据序列化为 JSON 字符串
        template <typename T>
        static std::string serialize(const T& data) {
            try {
                // 将数据转换为 JSON 对象
                nlohmann::json j = data;

                // 将 JSON 对象转换为字符串
                return j.dump(); 

            } catch(const std::exception& e) {
                LOG_ERROR("JSON serialization error: {}", e.what());
                return "";
            }
        }

        // 将 JSON 字符串反序列化为数据
        template <typename T>
        static bool deserialize(const std::string& buffer, T& data) {
            try {
                // 将 JSON 字符串解析为 JSON 对象
                nlohmann::json j = nlohmann::json::parse(buffer);

                // 将 JSON 对象转换为数据
                data = j.get<T>();

                return true;

            } catch(const std::exception& e) {
                LOG_ERROR("JSON deserialization error: {}", e.what());
                return false;
            }

        }

    };

} // namespace cookrpc