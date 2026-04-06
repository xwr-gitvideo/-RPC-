#include "zk_conn_handler.h"
#include "load_balancer.h"
#include "registry_config.h"
#include "service_registry.h"
#include "log_manager.h"
#include <thread>
#include <stdexcept>

namespace cookrpc {

    //初始化ZooKeeper连接处理器，JSON格式的配置
    bool ZkConnHandler::initZkConnHandler(const nlohmann::json &config) {
        try {
            //1.检查配置是否为空
            if (config.empty()) {
                LOG_ERROR("ZkConnHandler initialization failed: empty configuration");
                return false;
            }

            //2.解析配置参数
            try {
                std::string host = config.value("zk_host", "localhost");
                int port = config.value("zk_port", 2181);
                std::string zk_namespace = config.value("zk_namespace", "/cookrpc");
                int retry_interval = config.value("zk_retry_interval", 5);
                setZkHost(host);
                setZkPort(std::to_string(port));
                setZkNamespace(zk_namespace);
                setZkRetryInterval(retry_interval);

            } catch (const std::exception &e) {
                LOG_ERROR("Error parsing ZkConnHandler configuration: {}", e.what());
                cleanup();  //确保资源清理
                return false;
            }

            //3.确保ZooKeeper连接可用
            bool is_connected = ensureZkConnection();
            if (!is_connected) {
                LOG_ERROR("Failed to establish ZooKeeper connection during initialization");
                cleanup();  //确保资源清理
                return false;
            }

            //4.检查ZooKeeper客户端是否初始化成功
            if (!zk_client_) {
                LOG_ERROR("ZooKeeper client is null after initialization");
                cleanup();
                return false;
            }

            return true;
        } catch (const std::exception &e) {
            LOG_ERROR("Exception in initZkConnHandler: {}", e.what());
            cleanup();  //确保资源清理
            return false;
        }
    }


    //设置ZooKeeper 主机地址
    void ZkConnHandler::setZkHost(const std::string host) {
        std::lock_guard<std::mutex> lock(mutex_);
        zh_host_ = host;
    }


    //设置ZooKeeper 端口
    void ZkConnHandler::setZkPort(const std::string port) {
        std::lock_guard<std::mutex> lock(mutex_);
        zk_port_ = std::stoi(port);
    }


    //设置ZooKeeper 命名空间
    void ZkConnHandler::setZkNamespace(const std::string& zk_namespace) {
        std::lock_guard<std::mutex> lock(mutex_);
        zk_namespace_ = zk_namespace;
    }


    //设置重试间隔
    void ZkConnHandler::setZkRetryInterval(int seconds) {
        std::lock_guard<std::mutex> lock(mutex_);
        retry_interval_ = std::chrono::seconds(seconds);
    }


    //确保客户端与ZooKeeper连接可用(连接不存在就创建，连接断开就重新连接)
    bool ZkConnHandler::ensureZkConnection() {
        //1.惰性初始化ZooKeeper客户端（创建客户端句柄）
        if (!zk_client_) {
            std::string connection_string = zh_host_ + ":" + std::to_string(zk_port_);
            LOG_INFO("Attempting to connect to ZooKeeper at {}:{}", zh_host_, zk_port_);
            zk_client_ = zookeeper_init(connection_string.c_str(), global_watcher, retry_interval_.count() * 1000, nullptr, this, 0);
            if (!zk_client_) {
                LOG_ERROR("Failed to initialize ZooKeeper client");
                return false;
            }
        }

        //2.连接状态检查与重试机制（确保连接成功）
        int retry_count = 0;
        const int max_retries = 3;

        //在连接状态不为CONNECTED时，进行重试，直到达到最大重试次数
        while (retry_count < max_retries) {
            //检查连接状态
            int state = zoo_state(zk_client_);
            const char* state_str;

            //状态字符串化，便于日志输出
            if (state == ZOO_CONNECTED_STATE) {
                state_str = "CONNECTED";
            } else if (state == ZOO_CONNECTING_STATE) {
                state_str = "CONNECTING";
            } else if (state == ZOO_ASSOCIATING_STATE) {
                state_str = "ASSOCIATING";
            } else if (state == ZOO_EXPIRED_SESSION_STATE) {
                state_str = "EXPIRED_SESSION";
            } else if (state == ZOO_AUTH_FAILED_STATE) {
                state_str = "AUTH_FAILED";
            } else {
                state_str = "UNKNOWN";
                LOG_ERROR("Unknown ZooKeeper state: {}", state);
            }

            //连接成功，退出重试循环
            if (state == ZOO_CONNECTED_STATE) {
                LOG_INFO("Successfully connected to ZooKeeper at {}:{}", zh_host_, zk_port_);
                return true;
            } else {
                //连接未成功，记录警告日志并等待重试间隔后重试
                LOG_WARN("ZooKeeper connection state: {}. Retrying in {} seconds...", state_str, retry_interval_.count());
            }

            //不可恢复的连接状态，立即清理资源
            if (state == ZOO_EXPIRED_SESSION_STATE || state == ZOO_AUTH_FAILED_STATE) {
                LOG_ERROR("ZooKeeper session expired or authentication failed. Cleaning up and retrying...");
                cleanup();
                zk_client_ = nullptr;  //确保客户端指针重置
            }

            //等待重试间隔后再次检查连接状态
            std::this_thread::sleep_for(std::chrono::seconds(retry_interval_.count()));
            retry_count++;
        }

        LOG_ERROR("Failed to establish ZooKeeper connection after retries");
        cleanup();  //确保资源清理
        return false;
    }


    //获取指定命名空间（路径）下的所有服务器列表
    std::vector<std::string> ZkConnHandler::getAllServers(const std::string& zk_namespace) {
        //确保ZooKeeper连接可用
        if (!ensureZkConnection()) {
            LOG_ERROR("Cannot get servers: ZooKeeper connection is not available");
            return {};
        }

        std::lock_guard<std::mutex> lock(servers_mutex_);
        try {
            struct String_vector children;

            //获取指定命名空间下的所有子节点（服务器列表）
            int ret = zoo_wget_children(zk_client_, zk_namespace.c_str(), 
                                   childrenWatcher, this, &children);
            if (ret != ZOK) {
                LOG_ERROR("Failed to get children for namespace {}: {}", zk_namespace, zerror(ret));
                return {};
        }

            //处理获取到的子节点
            std::vector<std::string> servers;
            servers.reserve(children.count);
            //遍历子节点列表，获取每个子节点的数据（服务器地址），并添加到服务器列表中
            for (int i = 0; i < children.count; ++i) {
                std::string node_path = zk_namespace + "/" + children.data[i];
                char buffer[4096];  //足够大的缓冲区
                int buffer_len = sizeof(buffer);

                //获取每个子节点的数据（服务器地址），并添加到服务器列表中
                int ret = zoo_get(zk_client_, node_path.c_str(), 0, buffer, &buffer_len, nullptr);
                //ZOK表示成功，buffer_len > 0表示有数据返回，才将服务器地址添加到列表中
                if (ret == ZOK && buffer_len > 0) {
                    servers.emplace_back(buffer, buffer_len);
                } else {
                    //获取节点数据失败，记录错误日志但继续处理其他节点
                    LOG_ERROR("Failed to get data for node {}: {}", node_path, zerror(ret));
                }

            }

            //释放 ZooKeeper 分配的内存（重要！）
            deallocate_String_vector(&children);

            // 记录获取到的服务器数量
            LOG_DEBUG("Retrieved {} servers from namespace {}", servers.size(), zk_namespace);

            return servers;

        } catch (const std::exception& e) {
            LOG_ERROR("Exception while getting servers: {}", e.what());
            return {};
        }

    }


    //从ZooKeeper更新服务器列表
    void ZkConnHandler::updateServersFromZk(const std::string& zk_namespace) {
        std::vector<std::string> servers = getAllServers(zk_namespace);
        {
            std::lock_guard<std::mutex> lock(servers_mutex_);
            servers_ = std::move(servers);  //使用移动语义避免不必要的复制，提高性能
        }
        LOG_INFO("Updated server list from ZooKeeper for namespace {}: {} servers found", zk_namespace, servers_.size());

        //重新设置监听器（因为getAllServers中使用了zoo_wget_children，所以这里不需要重复设置）
    }


    //获取单个服务器地址（服务发现+负载均衡）
    std::string ZkConnHandler::getServer(const std::string& zk_namespace) {
        //确保ZooKeeper连接可用
        if (!ensureZkConnection()) {
            LOG_ERROR("Cannot get server: ZooKeeper connection is not available");
            return "";
        }

        // 检查是否需要设置监听器
        {
            std::lock_guard<std::mutex> lock(watch_mutex_);
            if (watched_namespace_ != zk_namespace) {
                // 首次获取该命名空间的服务器，设置监听器
                if (watchServers(zk_namespace)) {
                    LOG_INFO("Started watching namespace: {}", zk_namespace);
                }
            }
        }

        //更新服务器列表
        updateServersFromZk(zk_namespace);

        //获取负载均衡器实例
        auto load_balancer = LoadBalancer::getInstance();
        if (!load_balancer) {
            LOG_ERROR("LoadBalancer instance is null");
            return "";
        }

        //选择一个服务器地址返回
        std::vector<std::string> servers_copy;
        {
            std::lock_guard<std::mutex> lock(servers_mutex_);
            servers_copy = servers_;  //复制服务器列表，避免锁定时间过长
        }

        if (servers_copy.empty()) {
            LOG_WARN("No servers available in namespace {}", zk_namespace);
            return "";
        }

        //调用负载均衡器选择一个服务器地址
        std::string selected_server = load_balancer->selectServer(servers_copy);
        LOG_INFO("Selected server: {} from namespace {}", selected_server, zk_namespace);
        return selected_server;
    }

    //获取或创建ServiceRegistry实例
    ServiceRegistry* ZkConnHandler::getOrCreateServiceRegistry() {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!zk_client_) {
            ensureZkConnection(); // 先确保连接建立
        }

        //如果ServiceRegistry实例不存在，则创建一个新的实例
        if (!service_registry_) {
            service_registry_ = std::make_unique<ServiceRegistry>(zk_client_);
            LOG_INFO("Created new ServiceRegistry instance");
        }
        return service_registry_.get();
    }


    //创建 ServiceRegistry 实例(内部使用)
    bool ZkConnHandler::createServiceRegistryIfNeeded() {
        std::lock_guard<std::mutex> lock(mutex_);

        //如果ServiceRegistry实例已经存在，直接返回true
        if (service_registry_) {
            return true;
        }

        //否则，尝试创建一个新的ServiceRegistry实例
        try {
            if (!zk_client_) {
                ensureZkConnection(); // 先确保连接建立
            }

            //1.创建ServiceRegistry实例
            service_registry_ = std::make_unique<ServiceRegistry>(zk_client_);

            //2.等待建立连接(ZooKeeper连接是异步的，可能需要一些时间才能完成连接)，这里简单地等待一段时间，实际应用中可以使用更复杂的机制（例如条件变量）来等待连接完成
            std::this_thread::sleep_for(std::chrono::seconds(1));

            //3.检查ServiceRegistry实例是否成功连接到ZooKeeper服务器
            if (!service_registry_->isConnected()) {
                LOG_ERROR("Failed to connect to ZooKeeper in ServiceRegistry");
                service_registry_.reset();  //确保实例被重置
                return false;
            }

            LOG_INFO("Created new ServiceRegistry instance");
            return true;
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to create ServiceRegistry instance: {}", e.what());
            service_registry_.reset();  //确保实例被重置
            return false;
        }
    }


    // 注册单个服务
    bool ZkConnHandler::registerService(const std::string &service_name, const std::string &service_address) {
        ServiceRegistry *registry = getOrCreateServiceRegistry();
        if (!registry) {
            LOG_ERROR("Cannot register service: ServiceRegistry instance is not available");
            return false;
        }
        return registry->registerService(service_name, service_address);
    }


    //从配置文件批量注册服务
        bool ZkConnHandler::registerServiceFromConfig(const cookrpc::ServiceRegistryConfig* registry_config) {
        //没有配置，不算错误（没有服务需要注册）
        if (!registry_config) {
            LOG_WARN("No registry configuration provided, skipping service registration");
            return true;
        }

        try {
            //获取ServiceRegistry实例
            ServiceRegistry* registry = getOrCreateServiceRegistry();
            if (!registry) {
                LOG_ERROR("Cannot register services: ServiceRegistry instance is not available");
                return false;
            }

            //从配置中获取服务名称和地址，并注册服务
            const std::string& service_name = registry_config->GetServiceName();
            const std::vector<RegistryInfo>& registry_nodes = registry_config->GetRegistryNodes();

            for (const auto& node : registry_nodes) {
                std::string service_address = node.address + ":" + std::to_string(node.port);
                if (registry->registerService(service_name, service_address)) {
                    LOG_INFO("Registered service {} at address {}", service_name, service_address);
                } else {
                    LOG_ERROR("Failed to register service {} at address {}", service_name, service_address);
                }
            }

            return true;

        } catch (const std::exception& e) {
            LOG_ERROR("Exception while registering services from config: {}", e.what());
            return false;
        }
    }

    //初始化 ZooKeeper 客户端
    bool ZkConnHandler::initZkClient() {
        //确保ZooKeeper连接可用
        return ensureZkConnection();
    }


    //全局ZooKeeper事件监听器，监听 ZooKeeper 的连接状态变化
    void ZkConnHandler::global_watcher(zhandle_t *zh, int type, int state, const char* path, void* watcherCtx) {
        //将 watcherCtx 转换为 ZkConnHandler 实例指针，以便在回调函数中访问实例成员变量和方法
        ZkConnHandler* handler = static_cast<ZkConnHandler*>(watcherCtx);
        if (!handler) {
            LOG_ERROR("Global watcher called with null handler context");
            return;
        }

        //连接状态变化时，更新连接状态并记录日志
        if (type == ZOO_SESSION_EVENT) {
            if (state == ZOO_CONNECTED_STATE) {
                LOG_INFO("ZooKeeper session connected");

                // 重新连接后，重新设置监听器
                std::lock_guard<std::mutex> lock(handler->watch_mutex_);
                if (!handler->watched_namespace_.empty()) {
                    handler->watchServers(handler->watched_namespace_);
                    LOG_INFO("Re-watched namespace after reconnection: {}", handler->watched_namespace_);
                }
            } else if (state == ZOO_CONNECTING_STATE) {
                LOG_INFO("ZooKeeper session connecting");
            } else if (state == ZOO_ASSOCIATING_STATE) {
                LOG_INFO("ZooKeeper session associating");
            } else if (state == ZOO_EXPIRED_SESSION_STATE) {
                LOG_WARN("ZooKeeper session expired");
            } else if (state == ZOO_AUTH_FAILED_STATE) {
                LOG_ERROR("ZooKeeper authentication failed");
            } else if(state == 999) {
                LOG_WARN("ZooKeeper not connected");
            } else {
                LOG_ERROR("Unknown ZooKeeper session state: {}", state);
            }
        }
    }

    //清理资源
    void ZkConnHandler::cleanup() {
        std::lock_guard<std::mutex> lock(mutex_);

         // 清理监听相关资源
        {
            std::lock_guard<std::mutex> watch_lock(watch_mutex_);
            watched_namespace_.clear();
        }

        // 清理 ZooKeeper 客户端连接
        if (zk_client_) {
            zookeeper_close(zk_client_);
            zk_client_ = nullptr;
        }

        // 清理 ServiceRegistry 实例
        if (service_registry_) {
            service_registry_.reset();
        }

        // 清理服务器列表
        {
            std::lock_guard<std::mutex> servers_lock(servers_mutex_);
            servers_.clear();
        }

        // 其他成员变量重置
        zh_host_.clear();
        zk_port_ = 0;
        zk_namespace_.clear();
        retry_interval_ = std::chrono::seconds(0);
    }

    //析构函数（RAII）
    ZkConnHandler::~ZkConnHandler() {
        cleanup();
    }


    // 子节点变化监听器实现
    void ZkConnHandler::childrenWatcher(zhandle_t* zh, int type, int state, const char* path, void* watcherCtx) {
        ZkConnHandler* handler = static_cast<ZkConnHandler*>(watcherCtx);
        if (!handler) {
            LOG_ERROR("Children watcher called with null handler context");
            return;
        }

        // 只处理子节点变化事件
        if (type == ZOO_CHILD_EVENT) {
            LOG_INFO("Children changed for path: {}, updating server list", path);
            
            // 重新获取服务器列表
            std::string namespace_path(path);
            handler->updateServersFromZk(namespace_path);
            
            // 重新设置监听器（ZooKeeper的watcher是一次性的）
            handler->watchServers(namespace_path);
        }
    }

    // 监听指定路径的子节点变化
    bool ZkConnHandler::watchServers(const std::string& zk_namespace) {
        if (!zk_client_) {
            LOG_ERROR("Cannot watch servers: ZooKeeper client is not available");
            return false;
        }

        std::lock_guard<std::mutex> lock(watch_mutex_);
        
        // 保存当前监听的命名空间
        watched_namespace_ = zk_namespace;
        
        // 设置子节点监听器
        struct String_vector children;
        int ret = zoo_wget_children(zk_client_, zk_namespace.c_str(), 
                                   childrenWatcher, this, &children);
        
        if (ret == ZOK) {
            deallocate_String_vector(&children);
            LOG_DEBUG("Started watching children for namespace: {}", zk_namespace);
            return true;
        } else {
            LOG_ERROR("Failed to watch children for namespace {}: {}", 
                     zk_namespace, zerror(ret));
            return false;
        }
    }

    
} //namespace cookrpc