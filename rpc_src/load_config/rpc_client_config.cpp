#include "rpc_client_config.h"
#include "log_manager.h"

namespace cookrpc {

    bool RpcClientConfig::InitRpcClientConfig(const std::string& config_filename) {
        try {
            //打开文件
            std::ifstream file(config_filename);
            if (!file.is_open()) {
                LOG_ERROR("Failed to open RPC client config file: {}", config_filename);
                return false;
            }

            //解析JSON配置文件
            nlohmann::json config = nlohmann::json::parse(file);

            //从JSON对象中提取RPC客户端配置参数，并设置成员变量(使用value（）方法提供默认值)
            SetZkHost(config.value("zk_host", "localhost"));
            SetZkPort(config.value("zk_port", 2181));
            SetZkNamespace(config.value("zk_namespace", "/cookrpc"));
            SetServerPort(config.value("server_port", 8989));
            SetTimeoutMs(config.value("timeout_ms", 3000));
            SetRetryTimes(config.value("retry_times", 3));

            // 验证配置参数的合理性
            if (timeout_ms_ <= 0) {
                LOG_ERROR("Invalid timeout_ms: {}", timeout_ms_);
                return false;
            }

            if (retry_times_ < 0) {
                LOG_ERROR("Invalid retry_times: {}", retry_times_);
                return false;
            }

            if (zk_port_ <= 0 || zk_port_ > 65535) {
                LOG_ERROR("Invalid ZooKeeper port: {}", zk_port_);
                return false;
            }

            LOG_INFO("RPC Client Config loaded: zk_host={}, zk_port={}, timeout_ms={}, retry_times={}",
                zk_host_, zk_port_, timeout_ms_, retry_times_);

            return true;
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to initialize RpcClientConfig: {}", e.what());
            return false;
        }
    }
}