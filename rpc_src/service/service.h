#pragma once

#include <string>

namespace cookrpc {

    // RPC服务抽象接口类
    class Service {
    public:
        virtual ~Service() = default;

        //获取服务名称
        virtual std::string getServiceName() const = 0;

        //处理RPC请求,method_name:方法名称,args:参数,result:结果
        virtual bool handleRequest(const std::string& method_name, const std::string& args, std::string& result) = 0;

    private:
    };

} // namespace cookrpc