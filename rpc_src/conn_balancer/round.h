#pragma once
#include "load_balancer.h"
#include <atomic>

namespace cookrpc
{

    // 基于轮询算法的负载均衡器实现
    class RoundRobinLoadBalancer : public LoadBalancer
    {
    public:
        // 构造函数，初始化原子索引为0
        RoundRobinLoadBalancer() : current_index_(0) {}

        // 选择一个服务实例，采用轮询方式分配
        std::string select(const std::vector<std::string> &instances) override
        {
            if (instances.empty())
            {
                // 如果没有可用实例，返回空字符串
                return "";
            }
            // 使用原子操作递增索引，并通过模运算确保索引在有效范围内
            // 这样可以避免多线程下的竞态条件
            size_t index = current_index_.fetch_add(1) % instances.size();
            return instances[index];
        }

    private:
        // 当前轮询到的实例索引，使用原子类型保证线程安全
        std::atomic<size_t> current_index_;
    };

} // namespace cookrpc
