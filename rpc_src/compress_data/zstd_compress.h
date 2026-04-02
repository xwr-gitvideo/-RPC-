#pragma once

#include <zstd.h>
#include <vector>
#include <string>
#include <memory>
#include <mutex>

namespace cookrpc {

    //压缩级别枚举类:级别越高压缩率越好,但压缩速度越慢
    enum class Level {
        FASTEST = 1,  //最快的压缩级别,压缩率较低
        DEFAULT = 3,  //默认的压缩级别,压缩率和速度均衡
        BETTER = 7,   //更好的压缩级别,中等速度
        BEST = 19,    //最好的压缩级别,合理速度
        MAX = 22,     //最大压缩级别,压缩率最高但速度最慢(离线场景)
    };

    class ZstdCompress {
    public:
        //单例模式
        static ZstdCompress& getInstance() {
            static ZstdCompress instance;
            return instance;
        }

        //压缩字符串(src:待压缩数据, dst:压缩后数据, level:压缩级别)
        bool CompressString(const std::string& src, std::string& dst, Level level = Level::DEFAULT);

        //解压字符串
        bool DecompressString(const std::string& src, std::string& dst);

        //压缩二进制数据(src:待压缩数据, src_len:数据长度, dst:压缩后数据, level:压缩级别)
        bool CompressData(const char* src, size_t src_len, std::vector<char>& dst, Level level = Level::DEFAULT);

        //解压二进制数据
        bool DecompressData(const char* src, size_t src_len, std::vector<char>& dst);

        //获取压缩后的最大可能大小
        size_t GetMaxCompressedSize(size_t src_len) const {
            return ZSTD_compressBound(src_len);
        }

        //禁止拷贝和移动
        ZstdCompress(const ZstdCompress&) = delete;
        ZstdCompress& operator=(const ZstdCompress&) = delete;
        ZstdCompress(ZstdCompress&&) = delete;
        ZstdCompress& operator=(ZstdCompress&&) = delete;

    private:
        ZstdCompress() = default;
        ~ZstdCompress();
    };

} // namespace cookrpc