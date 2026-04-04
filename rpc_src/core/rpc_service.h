#pragma once

#include "service.h"
#include "log_manager.h"
#include <nlohmann/json.hpp>
#include <functional>
#include <unordered_map>


namespace cookrpc {

    // 实现具体服务（RpcService示例，也可以自定义其他示例提高可用性）
    class RpcService : public Service {
    public:
        RpcService() {
            // 初始化方法映射表，目前仅支持Echo方法
            method_map_["Echo"] = [this](const std::string& args, std::string& result) {
                return this->handleEcho(args, result);
            };

            // 以后可以在这里添加更多的方法处理函数，例如：
            // method_map_["Add"] = [this](const std::string& args, std::string& result) {
            //     return this->handleAdd(args, result);
            // };
        }

        //返回服务名称
        std::string getServiceName() const override {
            return "RpcService";
        }

        //处理RPC请求
        bool handleRequest(const std::string& method_name,
                           const std::string& args,
                           std::string& result) override {
            // 根据方法名调用对应的处理函数
            auto it = method_map_.find(method_name);
            if (it != method_map_.end()) {
                return it->second(args, result);  // 调用对应的处理函数

            } else {
                LOG_ERROR("Unknown method: {}", method_name);
                return false;
            }
        }

    private:
        bool handleEcho(const std::string& args, std::string& result) {
            try {
                // 1.解析JSON请求参数(反序列化)，假设请求参数是一个包含"message"字段的JSON对象
                nlohmann::json request = nlohmann::json::parse(args);

                // 2.从请求中提取消息内容
                std::string message = request.value("message", "");

                // 3.构造响应JSON对象
                nlohmann::json response;
                response["echo"] = "Welcome to CookRpc"; // 响应中包含一个欢迎消息
                response["message"] = message; // 将请求中的消息原样返回

                // 4.将响应对象（序列化）为字符串并返回
                result = response.dump();
                return true;

            } catch (const std::exception& e) {
                // 5.处理异常情况
                LOG_ERROR("Failed to handle Echo request: {}", e.what());

                nlohmann::json error_response;
                error_response["error"] = "Invalid request format"; // 构造错误响应
                result = error_response.dump();
                return false;
            }
        }

    private:
        using MethodHandler = std::function<bool(const std::string&, std::string&)>;
        std::unordered_map<std::string, MethodHandler> method_map_; // 方法名到处理函数的映射表

    };

    // 以后可以在这里添加更多的服务类，例如：
    // class MathService : public Service {
    //     // 实现MathService的具体方法处理函数，例如Add、Subtract等
    // };

} // namespace cookrpc