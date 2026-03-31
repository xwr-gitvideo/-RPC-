#pragma once
#include "load_balancer.h"
#include <random>

namespace cookrpc
{
    // 随机负载均衡器，实现 LoadBalancer 接口
    class RandomLoadBalancer : public LoadBalancer
    {
    public:
        // 构造函数，初始化随机数生成器
        RandomLoadBalancer() : rd_(), gen_(rd_()) {}

        // 从实例列表中随机选择一个实例返回
        std::string select(const std::vector<std::string> &instances) override
        {
            if (instances.empty())
            {
                return "";
            }
            std::uniform_int_distribution<> dis(0, instances.size() - 1);
            return instances[dis(gen_)];
        }

    private:
        std::random_device rd_; // 随机数种子
        std::mt19937 gen_;      // 随机数生成器
    };
}
