#pragma once
#include "load_balancer.h"
#include <map>
// WeightedRoundRobinLoadBalancer 实现了带权重的轮询负载均衡算法。
// 该类继承自 LoadBalancer，支持根据实例权重进行请求分发。
// 当前实现中，权重默认为 1，实际应用中可通过 setWeight 方法设置每个实例的权重。
// select 方法根据权重选择一个实例进行返回。
// 注意：权重信息存储在 weights_ 成员变量中，需确保线程安全。
// current_index_ 用于记录当前轮询的位置，支持原子操作以保证多线程安全。
namespace cookrpc
{

    class WeightedRoundRobinLoadBalancer : public LoadBalancer
    {
    public:
        WeightedRoundRobinLoadBalancer() : current_index_(0) {}

        // 实现 select 方法，根据权重选择一个实例进行返回
        std::string select(const std::vector<std::string> &instances) override
        {
            if (instances.empty())
            {
                return "";
            }

            // 这里简单处理，实际中可能需要从配置或服务注册中心获取权重
            std::vector<int> weights(instances.size(), 1);
            for (size_t i = 0; i < instances.size(); ++i)
            {
                auto it = weights_.find(instances[i]);
                if (it != weights_.end())
                {
                    weights[i] = it->second;
                }
            }

            int total_weight = 0;
            for (int weight : weights)
            {
                total_weight += weight;
            }

            current_index_ = (current_index_ + 1) % total_weight;

            int current_weight = 0;
            for (size_t i = 0; i < instances.size(); ++i)
            {
                current_weight += weights[i];
                if (current_index_ < current_weight)
                {
                    return instances[i];
                }
            }
            return instances[0];
        }

    private:
        std::atomic<int> current_index_;

        void setWeight(const std::string &instance, int weight)
        {
            weights_[instance] = weight;
        }

        std::map<std::string, int> weights_;
    };
}
