#include "service_registry.h"
#include <thread>
#include <chrono>

// 定义静态成员变量 ROOT_PATH 的值为 "/cookrpc"，这是 ZooKeeper 中的根节点路径，所有服务注册的节点都挂在这个根节点下。
const std::string ServiceRegistry::ROOT_PATH = "/cookrpc";

//构造函数
ServiceRegistry::ServiceRegistry(const std::string& zk_hosts) : zk_handle_(nullptr), is_connected_(false) {
        //1.设置日志级别
        zoo_set_debug_level(ZOO_LOG_LEVEL_ERROR); // 设置日志级别为 ERROR，减少不必要的日志输出

        //2.初始化Zookeeper客户端连接
        zk_handle_ = zookeeper_init(
            zk_hosts.c_str(),                 // ZooKeeper服务器地址，例如 "localhost:2181"
            ServiceRegistry::globalWatcher,   // 全局回调函数，当连接状态发生变化时会调用这个函数
            30000,                            // 会话超时时间，单位为毫秒，这里设置为30秒
            0,                                // 客户端ID，通常设置为0表示由ZooKeeper服务器分配一个唯一的ID
            this,                             // 用户定义的上下文数据，这里传递当前对象的指针，以便在回调函数中访问成员变量
            0                                 // flags参数，通常设置为0表示默认行为
        );

        //3.检查连接是否成功
        if (!zk_handle_) {
            LOG_ERROR("Failed to connect to ZooKeeper at {}", zk_hosts);
            return;
        } else {
            LOG_INFO("Successfully connected to ZooKeeper at {}", zk_hosts);
        }

        //4.等待连接建立，最多等待10秒，如果连接成功则继续，否则输出警告信息
        int max_wait_time = 10;
        for (int i = 0; !is_connected_ && i < max_wait_time; ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        if (!is_connected_) {
            LOG_WARN("Zookeeper connection timeout, but will keep trying in the background");
        } else {
            LOG_INFO("Connected to Zookeeper: {}", zk_hosts);
        }
    }

ServiceRegistry::ServiceRegistry(zhandle_t* existing_zk_handle)
    : zk_handle_(existing_zk_handle), is_connected_(true) {
    is_reused_connection_ = true;
    // 直接复用传入的 ZooKeeper 连接句柄，不需要调用 zookeeper_init 来创建新的连接
    if (!zk_handle_) {
        LOG_ERROR("ServiceRegistry received null zk handle!");
        is_connected_ = false;
        return;
    }

    // 直接复用连接，不需要 zookeeper_init！
    LOG_INFO("ServiceRegistry: Reused existing ZooKeeper connection");
}

//析构函数
ServiceRegistry::~ServiceRegistry() {
    if (zk_handle_) {
        // 只关闭自己创建的连接
        if (!is_reused_connection_) {
            try {
                zookeeper_close(zk_handle_);
            }
            catch (...) {}
        }
        zk_handle_ = nullptr;
    }
}

//全局回调函数
void ServiceRegistry::globalWatcher(zhandle_t *zh, int type, int state, const char* path, void *watcherCtx) {
    if (!watcherCtx) {
        LOG_ERROR("Watcher context is null");
        return;
    }

    // 将用户定义的上下文数据转换回 ServiceRegistry 对象指针，以便在回调函数中访问成员变量
    ServiceRegistry* registry = static_cast<ServiceRegistry*>(watcherCtx);

    // 根据事件类型和连接状态更新连接状态标志，并记录相关日志信息
    if (type == ZOO_SESSION_EVENT) { // ZOO_SESSION_EVENT 表示连接状态发生变化
        if (state == ZOO_CONNECTED_STATE) {
            // 当连接成功时
            registry->is_connected_ = true;
            LOG_INFO("ZooKeeper connection established");

        } else if (state == ZOO_EXPIRED_SESSION_STATE) {
            // 当会话过期时
            registry->is_connected_ = false;
            LOG_WARN("ZooKeeper session expired");

        } else if (state == ZOO_AUTH_FAILED_STATE) {
            // 当认证失败时
            registry->is_connected_ = false;
            LOG_ERROR("ZooKeeper authentication failed");

        } else if (state == ZOO_CONNECTING_STATE) {
            // 当正在连接时
            registry->is_connected_ = false;
            LOG_INFO("ZooKeeper connecting...");

        } else if (state == ZOO_ASSOCIATING_STATE) {
            // 当正在关联时
            registry->is_connected_ = false;
            LOG_INFO("ZooKeeper associating...");

        } else {
            // 对于其他未知的连接状态
            registry->is_connected_ = false;
            LOG_WARN("ZooKeeper connection state changed: type={}, state={}", type, state);
        }
    }
}

//递归创建父路径
bool ServiceRegistry::ensurePath(const std::string& path) {
    //1.如果路径为空，直接返回 true，表示路径存在（根路径总是存在的）
    if (path.empty()) {
        return true;
    }

    //2.如果 ZooKeeper 连接句柄为 null，记录错误日志并返回 false，表示无法确保路径存在
    if (!zk_handle_) {
        LOG_ERROR("ZooKeeper handle is null, cannot ensure path: {}", path);
        return false;
    }

    //3.递归创建父路径，确保父路径存在，如果父路径不存在且创建失败，则返回 false
    size_t pos = path.find_last_of('/'); // 查找路径中最后一个 '/' 的位置，以便获取父路径
    if (pos != std::string::npos && pos > 0) {
        std::string parent_path = path.substr(0, pos); // 从开头一直截取到最后一个 / 前面，获取父路径。
        if (parent_path != "/" && !ensurePath(parent_path)) { // 递归确保父路径存在，如果父路径不存在且创建失败，则返回 false
            LOG_ERROR("Failed to ensure parent path: {}", parent_path);
            return false;
        }
    }

    struct Stat stat;
    int ret = zoo_exists(zk_handle_, path.c_str(), 0, &stat); // 检查路径是否存在，zoo_exists 函数会返回路径的状态，如果路径存在则返回 0，否则返回错误码]
    
    if (ret == ZOK) {
        //4.如果路径存在，直接返回 true，表示路径已经存在
        return true;

    } else if (ret == ZNONODE) {
        //5.如果路径不存在，尝试创建路径，如果创建成功则返回 true，否则记录错误日志并返回 false
        ret = zoo_create(zk_handle_, path.c_str(), nullptr, 0, &ZOO_OPEN_ACL_UNSAFE, 0, nullptr, 0); // 创建路径，zoo_create 函数会尝试创建指定路径，如果创建成功则返回 0，否则返回错误码

        if (ret == ZOK) { 
            //6.如果创建成功，记录日志信息并返回 true，表示路径已经存在（刚刚创建的路径）
            LOG_INFO("Created path: {}", path);
            return true;

        } else if (ret == ZNODEEXISTS) {
            //7.如果创建失败但错误码是 ZNODEEXISTS，说明路径已经被其他客户端创建了，记录日志信息并返回 true，表示路径已经存在
            LOG_INFO("Path already exists (created by another client): {}", path);
            return true;
        } else {
            LOG_ERROR("Failed to create path: {}, error code: {}", path, ret);
            return false;
        }
    } else {
        LOG_ERROR("Failed to check path existence: {}, error code: {}", path, ret);
        return false;
    }
    
}

//创建节点
bool ServiceRegistry::createNode(const std::string& path, const std::string& data, int flags) {
    // 检查 ZooKeeper 连接句柄
    if (!zk_handle_) {
        LOG_ERROR("ZooKeeper handle is null, cannot create node: {}", path);
        return false;
    }

    // 创建节点，zoo_create 函数会尝试创建指定路径的节点，并将数据写入节点
    int ret = zoo_create(zk_handle_, path.c_str(), data.c_str(), data.size(), &ZOO_OPEN_ACL_UNSAFE, flags, nullptr, 0); 
    
    // 如果创建成功，记录日志信息并返回 true，表示节点已经创建成功
    if (ret == ZOK) {
        LOG_INFO("Created node: {}", path);
        return true;
    } else if(ret == ZNODEEXISTS) {
        // 如果创建失败但错误码是 ZNODEEXISTS，说明节点已经存在了，记录日志信息并返回 true，表示节点已经存在（可能是之前创建的节点）
        LOG_INFO("Node already exists: {}", path);
        return true;
    } else {
        LOG_ERROR("Failed to create node: {}, error code: {}", path, ret);
        return false;
    }
}

//注册服务
bool ServiceRegistry::registerService(const std::string& service_name, const std::string& service_address) {
    //1.检查连接状态，如果没有连接到 ZooKeeper 服务器，记录错误日志并返回 false，表示注册失败
    if (!is_connected_) {
        LOG_ERROR("Not connected to ZooKeeper, cannot register service: {}", service_name);
        return false;
    }

    //2.检查 ZooKeeper 连接句柄是否为 null，如果为 null，记录错误日志并返回 false，表示注册失败
    if (!zk_handle_) {
        LOG_ERROR("ZooKeeper handle is null, cannot register service: {}", service_name);
        return false;
    }

    //3.确保服务类型路径存在（持久节点）
    std::string service_path = ROOT_PATH + "/" + service_name; // 构建服务节点的路径，例如 /cookrpc/service_name
    if (!ensurePath(service_path)) { // 确保服务节点的路径存在，如果不存在则创建路径，如果创建失败则返回 false，表示注册失败
        LOG_ERROR("Failed to ensure service path: {}", service_path);
        return false;
    }

    //4.创建服务节点，使用临时顺序节点，这样每个实例都会有一个唯一的节点，节点的数据是服务地址，例如 /cookrpc/service_name/instance0000000001
    std::string instance_path = service_path + "/instance";
    if (!createNode(instance_path, service_address, ZOO_EPHEMERAL | ZOO_SEQUENCE)) {
        LOG_ERROR("Failed to create instance node for service: {}", service_name);
        return false;
    }

    //5.如果创建成功，记录日志信息并返回 true，表示服务注册成功
    LOG_INFO("Registered service: {} with address: {}", service_name, service_address);
    return true;
}

//检查连接状态
bool ServiceRegistry::isConnected() const {
    if (!zk_handle_) {
        LOG_ERROR("ZooKeeper handle is null, cannot check connection status");
        return false;
    }

    return is_connected_;
}

// 子节点监听回调（服务上下线会触发这里）
void ServiceRegistry::childrenWatcher(zhandle_t* zh, int type, int state, const char* path, void* watcherCtx) {
    if (!watcherCtx) return;

    // 将用户定义的上下文数据转换回 ServiceRegistry 对象指针，以便在回调函数中访问成员变量
    ServiceRegistry* registry = static_cast<ServiceRegistry*>(watcherCtx);

    if (type == ZOO_CHILD_EVENT && state == ZOO_CONNECTED_STATE) {
        LOG_INFO(" Children change for path: {}", path);
        // 这里可以添加处理逻辑
    }
}

// 服务发现
std::vector<std::string> ServiceRegistry::discoverService(const std::string& service_name) {
    std::vector<std::string> res;
    if (!is_connected_ || !zk_handle_) return res;

    std::string path = ROOT_PATH + "/" + service_name;
    struct String_vector children;

    // 使用正确的监听器回调
    int ret = zoo_wget_children(zk_handle_, path.c_str(), 
                               childrenWatcher,  // 使用成员函数指针
                               this,             // 传递this作为上下文
                               &children);
    
    if (ret != ZOK) {
        LOG_ERROR("Failed to get children for path: {}, error code: {}", path, ret);
        return res;
    }

    for (int i = 0; i < children.count; ++i) {
        std::string node = path + "/" + children.data[i];
        char buf[128];
        int len = sizeof(buf);
        if (zoo_get(zk_handle_, node.c_str(), 0, buf, &len, nullptr) == ZOK) {
            res.emplace_back(buf, len);
        }
    }

    deallocate_String_vector(&children);
    return res;
}