#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <functional>
#include "log_manager.h"


namespace cookrpc {

    class LoadBalancer {
    protected:
        //改为protected构造函数，防止外部直接创建 LoadBalancer 对象，同时允许派生类调用构造函数进行初始化
        LoadBalancer() noexcept = default; 

    public:
        //虚析构函数，确保派生类对象被正确销毁
        virtual ~LoadBalancer() = default;

        //单例获取函数
        static std::shared_ptr<LoadBalancer> getInstance();

        //根据负载均衡算法类型初始化负载均衡器，默认为 "random"随机，返回一个布尔值表示初始化是否成功。
        static bool initBalancer(const std::string& type = "random");

        //纯虚函数，接受一个服务实例列表，并根据负载均衡算法选择一个实例返回，返回值是被选中实例的地址字符串。
        virtual std::string select(const std::vector<std::string>& instances) = 0;

        //对外提供的主要接口，接受一个服务实例列表，并调用 select 函数来选择一个实例返回，返回值是被选中实例的地址字符串。
        static std::string selectServer(const std::vector<std::string>& services);

    private:
        static std::shared_ptr<LoadBalancer> instance_;  //单例实例
        static std::mutex mutex_;                        //互斥锁，保护单例实例的创建过程，确保线程安全

        LoadBalancer(const LoadBalancer& ) = delete;
        LoadBalancer& operator=(const LoadBalancer& ) = delete;
    };



    
} //namespace cookrpc