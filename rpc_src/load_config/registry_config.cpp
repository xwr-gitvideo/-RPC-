#include "registry_config.h"
#include "log_manager.h"
#include <fstream>

namespace cookrpc {

    bool ServiceRegistryConfig::InitRegistryConfig(const string& config_file) {
        try {
            //打开文件
            std::ifstream file(config_file);
            if (!file.is_open()) {
                LOG_ERROR("Failed to open registry config file: {}", config_file);
                return false;
            }

            //解析JSON配置文件
            nlohmann::json config = nlohmann::json::parse(file);

            //从JSON对象中提取注册中心配置参数，并设置成员变量(使用value（）方法提供默认值)
            SetServiceName(config.value("service_name", "cookrpc"));
            SetServiceVersion(config.value("service_version", "1.0.0"));

            if (config.contains("registry_nodes") && config["registry_nodes"].is_array()) {
                for (const auto& node : config["registry_nodes"]) {
                    RegistryInfo info;
                    info.address = node.value("address", "");
                    info.port = node.value("port", 0);

                    if (info.address.empty() || info.port == 0) {
                        LOG_ERROR("Invalid registry node configuration: address={} port={}", info.address, info.port);
                        continue; //跳过无效的注册节点配置
                    }

                    registry_nodes_.push_back(info);
                }

                if (registry_nodes_.empty()) {
                    LOG_ERROR("No valid registry nodes found in config");
                    return false;
                }
            }

            LOG_INFO("Registry Config loaded: service_name={}, service_version={}, registry_nodes={}",
                     service_name_, service_version_, registry_nodes_.size());

            return true;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to initialize ServiceRegistryConfig: {}", e.what());
            return false;
        }
    }

} //namespace cookrpc