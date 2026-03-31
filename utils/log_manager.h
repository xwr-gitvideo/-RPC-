#pragma once
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <filesystem>
#include "spdlog/spdlog.h"
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/daily_file_sink.h>
#include "fmt/format.h"

using std::cerr;
using std::cout;
using std::endl;
using std::string;

// 基础日志宏
#define LOG_TRACE(...) SPDLOG_TRACE(__VA_ARGS__)
#define LOG_DEBUG(...) SPDLOG_DEBUG(__VA_ARGS__)
#define LOG_INFO(...) SPDLOG_INFO(__VA_ARGS__)
#define LOG_WARN(...) SPDLOG_WARN(__VA_ARGS__)
#define LOG_ERROR(...) SPDLOG_ERROR(__VA_ARGS__)
#define LOG_FATAL(...) SPDLOG_CRITICAL(__VA_ARGS__)

// 客户端专用日志宏
#define CLIENT_INFO(...) SPDLOG_INFO("[CLIENT]" __VA_ARGS__)
#define CLIENT_DEBUG(...) SPDLOG_DEBUG("[CLIENT]" __VA_ARGS__)
#define CLIENT_WARN(...) SPDLOG_WARN("[CLIENT]" __VA_ARGS__)
#define CLIENT_ERROR(...) SPDLOG_ERROR("[CLIENT]" __VA_ARGS__)
#define CLIENT_FATAL(...) SPDLOG_CRITICAL("[CLIENT]" __VA_ARGS__)

// 全特化，专门为 std::thread::id 类型提供了格式化实现，使其能够通过 fmt 库正确输出线程ID的字符串表示
template <>
struct fmt::formatter<std::thread::id> : fmt::formatter<string>
{
    template <typename T>
    // 将 std::thread::id 转换为字符串并格式化输出
    auto format(const std::thread::id &id, T &ctx)
    {
        std::ostringstream oss;
        oss << id;
        return fmt::formatter<string>::format(oss.str(), ctx); // 调用基类的格式化函数来处理字符串输出
    }
};

// 日志管理类
class Logger
{
public:
    // 通过该函数获取单例实例
    static Logger &GetInstance()
    {
        static Logger instance;
        return instance;
    }

    // 初始化日志系统
    bool Init(const string &log_dir = "../logs")
    {
        try
        {
            //创建日志目录
            std::filesystem::path log_path(log_dir);
            //检查目录是否存在，不存在则创建
            if (!std::filesystem::exists(log_path)) {
                if (!std::filesystem::create_directories(log_path)) {
                    std::cerr << "Failed to create log directory: " << log_dir << std::endl;
                    return false;
                }
            }

            //创建控制台日志记录器
            auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            if (!console_sink) {
                cerr << "Failed to create console sink" << endl；
                return false;
            }

            //创建文件日志记录器
            auto log_file = log_dir + "/cookrpc.log";
            auto file_sink = std::make_shared<spdlog::sinks::daily_file_format_sink_mt>(
                log_file, 0, 0
            );
            if (!file_sink) {
                cerr << "Faild to create file sink" << endl;
                return false;
            }

            std::vector<spdlog::sink_ptr> sinks = {console_sink, file_sink};
            logger_ = std::make_shared<spdlog::logger>("main", sinks.begin(), sinks.end());
            if (!logger_) {
                cerr << "Failed to create logger" << endl;
                return false;
            }

            //设置日志格式
            logger_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%t] %v");
            logger_->set_level(spdlog::level::trace);

            //设置默认日志
            spdlog::set_default_logger(logger_);

            return true;

        } catch(const std::exception& e) {
            cerr << "错误: " << e.what() << endl;
            return false;
        }
        
    }

    Logger(const Logger &) = delete;
    Logger &operator=(const Logger &) = delete;

private:
    Logger() = default;
    ~Logger() = default;
    std::shared_ptr<spdlog::logger> logger_;  //spdlog日志记录器实例
};
