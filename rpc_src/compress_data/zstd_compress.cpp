#include "zstd_compress.h"
#include <iostream>
#include <stdexcept>
#include "log_manager.h"

namespace cookrpc {

    //压缩字符串
    bool ZstdCompress::CompressString(const std::string& src, std::string& dst, Level level) {
        //1.处理空字符串
        if (src.empty()) {
            dst.clear();
            return true;
        }

        //2.计算压缩后的最大可能大小
        size_t const compressed_size = ZSTD_compressBound(src.size());
        if (compressed_size == ZSTD_CONTENTSIZE_ERROR) {
            LOG_ERROR("ZstdCompress::CompressString failed: invalid input size for compression");
            return false;
        }

        //3.分配足够的空间
        dst.resize(compressed_size);

        //4.执行压缩
        size_t const actual_size = ZSTD_compress(
            dst.data(), compressed_size,  //目标缓冲区和大小
            src.data(), src.size(),       //源缓冲区和大小
            static_cast<int>(level)       //压缩级别
        );

        //5.检查压缩结果
        if (ZSTD_isError(actual_size)) {
            LOG_ERROR("ZstdCompress::CompressString failed:{}" , ZSTD_getErrorName(actual_size));
            return false;
        }

        //6.调整目标字符串大小以匹配实际压缩数据大小
        dst.resize(actual_size);
        return true;
    }

    //解压字符串
    bool ZstdCompress::DecompressString(const std::string& src, std::string& dst) {
        //1.处理空字符串
        if (src.empty()) {
            dst.clear();
            return true;
        }

        //2.获取解压后的原始大小,如果无法获取则返回错误
        unsigned long long const decompressed_size = ZSTD_getFrameContentSize(src.data(),src.size());

        //3.检查解压大小是否有效
        if (decompressed_size == ZSTD_CONTENTSIZE_ERROR) {
            LOG_ERROR("ZstdCompress::DecompressString failed: not a valid compressed frame");
            return false;  //压缩数据无效
        }
        if (decompressed_size == ZSTD_CONTENTSIZE_UNKNOWN) {
            LOG_ERROR("ZstdCompress::DecompressString failed: original size unknown");
            return false;  //原始大小未知,无法解压(不支持流式压缩)
        }

        //4.分配足够的空间
        dst.resize(decompressed_size);

        //5.执行解压
        size_t const actual_size = ZSTD_decompress(
            dst.data(), decompressed_size,  //目标缓冲区和大小
            src.data(), src.size()          //源缓冲区和大小
        );

        //6.检查解压结果
        if (ZSTD_isError(actual_size)) {
            LOG_ERROR("ZstdCompress::DecompressString failed:{}" , ZSTD_getErrorName(actual_size));
            return false;
        }

        //7.调整目标字符串大小以匹配实际解压数据大小
        dst.resize(actual_size);
        return true;
    }

    //压缩二进制数据
    bool ZstdCompress::CompressData(const char* src, size_t src_len, std::vector<char>& dst, Level level) {
        //1.处理空数据或空指针
        if (!src || src_len == 0) {
            dst.clear();
            return true;
        }

        //2.计算压缩后的最大可能大小
        size_t const compressed_size = ZSTD_compressBound(src_len);

        //3.分配足够的空间
        dst.resize(compressed_size);

        //4.执行压缩
        size_t const actual_size = ZSTD_compress(
            dst.data(), compressed_size,  //目标缓冲区和大小
            src, src_len,                 //源缓冲区和大小
            static_cast<int>(level)       //压缩级别
        );

        //5.检查压缩结果
        if (ZSTD_isError(actual_size)) {
            LOG_ERROR("ZstdCompress::CompressData failed:{}" , ZSTD_getErrorName(actual_size));
            return false;
        }

        //6.调整目标缓冲区大小以匹配实际压缩数据大小
        dst.resize(actual_size);
        return true;
    }

    //解压二进制数据
    bool ZstdCompress::DecompressData(const char* src, size_t src_len, std::vector<char>& dst) {
        //1.处理空数据或空指针
        if (!src || src_len == 0) {
            dst.clear();
            return true;
        }

        //2.获取解压后的原始大小，如果无法获取则返回错误
        unsigned long long const decompressed_size = ZSTD_getFrameContentSize(src, src_len);

        //3.检查解压大小是否有效
        if (decompressed_size == ZSTD_CONTENTSIZE_ERROR) {
            LOG_ERROR("ZstdCompress::DecompressData failed: not a valid compressed frame");
            return false;  //压缩数据无效
        }
        if (decompressed_size == ZSTD_CONTENTSIZE_UNKNOWN) {
            LOG_ERROR("ZstdCompress::DecompressData failed: original size unknown");
            return false;  //原始大小未知,无法解压(不支持流式压缩)
        }

        //4.分配足够的空间
        dst.resize(decompressed_size);

        //5.执行解压
        size_t const actual_size = ZSTD_decompress(
            dst.data(), decompressed_size,  //目标缓冲区和大小
            src, src_len                    //源缓冲区和大小
        );

        //6.检查解压结果
        if (ZSTD_isError(actual_size)) {
            LOG_ERROR("ZstdCompress::DecompressData failed:{}" , ZSTD_getErrorName(actual_size));
            return false;
        }

        //7.调整目标缓冲区大小以匹配实际解压数据大小
        dst.resize(actual_size);
        return true;
    }

    //析构函数
    ZstdCompress::~ZstdCompress() {
        //目前没有需要清理的资源,如果将来需要可以在这里添加(例如流式文件等)
    }

} // namespace cookrpc