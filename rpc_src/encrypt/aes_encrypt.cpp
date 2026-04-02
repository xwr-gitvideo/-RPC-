#include "aes_encrypt.h"
#include "log_manager.h"
#include <random>
#include <stdexcept>
#include <algorithm>
#include <nlohmann/json.hpp>
#include <fstream>

namespace cookrpc {

    //工具函数的匿名命名空间，限制其作用域仅在当前文件内
    namespace {  
        // Base64 编码表
        const std::string BASE64_CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        // 生成指定长度的随机数序列
        std::string GenerateRandomBytes(size_t length) {
            std::string bytes;
            bytes.resize(length);
            std::random_device rd;  // 获取随机数种子
            std::mt19937 gen(rd()); // 使用 Mersenne Twister 算法的随机数生成器
            std::uniform_int_distribution<> dis(0, 255); // 定义分布范围为 0-255

            for (size_t i = 0; i < length; ++i) {
                bytes[i] = static_cast<char>(dis(gen)); // 生成随机字节并存储在字符串中
            }
            return bytes;
        }
    }


    // 获取单例实例
    AesEncrypt& AesEncrypt::getInstance() {
        // 使用局部静态变量实现单例模式，确保线程安全和唯一实例
        static AesEncrypt instance;
        // 确保主密钥只从配置文件中读取一次，并且在第一次调用 getInstance 时进行初始化
        if (instance.master_key_.empty()) {
            std::string master_key = getMasterKeyFromConfig();
            instance.master_key_ = master_key;
        }

        return instance;
    }


    // Base64 编码
    std::string AesEncrypt::Base64Encode(const std::string& input) const {
        std::string ret;
        int i = 0;
        int j = 0;
        unsigned char char_array_3[3];  // 存储3个原始字节
        unsigned char char_array_4[4];  // 存储4个编码后的6位字符

        // 将输入字符串转换为字节数组
        const unsigned char* bytes_to_encode = reinterpret_cast<const unsigned char*>(input.data());
        size_t in_len = input.size();

        //主编码循环，每次处理3个字节，转换为4个Base64字符
        while (in_len--) {
            //将当前字节存储在char_array_3中，并递增索引i
            char_array_3[i++] = *(bytes_to_encode++);
            //当i达到3时，说明已经收集了3个字节，可以进行编码
            if (i == 3) {
                //将3个字节转换为4个6位的Base64字符
                char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
                char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
                char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
                char_array_4[3] = char_array_3[2] & 0x3f;

                //将4个Base64字符添加到结果字符串中
                for (i = 0; i < 4; i++) {
                    ret += BASE64_CHARS[char_array_4[i]];
                }
                i = 0;  // 重置索引i，准备处理下一个3字节块
            }
        }

        //处理不足3字节的剩余字节
        if (i) {
            //用'\0'填充char_array_3中剩余的位置
            for (j = i; j < 3; j++) {
                char_array_3[j] = '\0';
            }

            //将3个字节转换为4个6位的Base64字符
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            //将转换后的Base64字符添加到结果字符串中
            for (j = 0; j < i + 1; j++) {
                ret += BASE64_CHARS[char_array_4[j]];
            }

            //根据剩余字节数添加适当数量的'='填充字符，因为Base64 最终长度必须是 4 的倍数！
            while (i++ < 3) {
                ret += '=';
            }
        }

        return ret;
    }

    // Base64 解码
    std::string AesEncrypt::Base64Decode(const std::string &input) const {
        std::string ret;
        // 建立一个反向映射表，将Base64字符映射回其对应的6位值
        std::vector<int> base64_index(256, -1);
        for (size_t i = 0; i < BASE64_CHARS.size(); ++i) {
            base64_index[static_cast<unsigned char>(BASE64_CHARS[i])] = i;
        }

        size_t int_len = input.size();
        int i = 0;
        int j = 0;
        int in_ = 0;
        unsigned char char_array_4[4], char_array_3[3];

        // 统计有效字符数量
        int valid_char_count = 0;

        // 主解码循环，每次处理4个Base64字符，转换为3个原始字节
        while (int_len-- && input[in_] != '=') {
            unsigned char c = input[in_++];
            int char_index = base64_index[c];

            // 如果遇到无效字符且不是填充字符'='，返回空字符串
            if (char_index == -1) {
                // 跳过空白字符（空格、换行等）
                if (c == ' ' || c == '\n' || c == '\r' || c == '\t'){
                    continue;
                }
                // 其他无效字符，解码失败
                return "";
            }

            valid_char_count++;
            char_array_4[i++] = c;

            // 当i达到4时，说明已经收集了4个Base64字符，可以进行解码
            if (i == 4) {
                // 将4个Base64字符转换为3个原始字节
                for (i = 0; i < 4; i++) {
                    char_array_4[i] = base64_index[char_array_4[i]];
                }

                // 根据Base64字符的6位值，将4个Base64字符转换为3个原始字节
                char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
                char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
                char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

                for (i = 0; i < 3; i++) {
                    ret += char_array_3[i];
                }
                i = 0;
            }
        }

        // 如果没有有效字符，返回空字符串
        if (valid_char_count == 0) {
            return "";
        }

        // 处理不足4个Base64字符的剩余字符
        if (i) {
            for (j = i; j < 4; j++) {
                char_array_4[j] = 0;
            }

            for (j = 0; j < 4; j++) {
                char_array_4[j] = base64_index[char_array_4[j]];
            }

            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

            // 只添加有效的字节，i-1是因为i已经被递增了(排除填充0)
            for (j = 0; j < i - 1; j++) {
                ret += char_array_3[j];
            }
        }

        return ret;
    }

    //移位加密算法
    std::string AesEncrypt::ShiftEncrypt(const std::string& input, const std::string& key) const {
        std::string result;
        result.reserve(input.size()); // 预先分配空间

        for (size_t i = 0; i < input.size(); ++i) {
            unsigned char c = input[i];             // 获取当前字符
            unsigned char k = key[i % key.size()];  // 获取对应的密钥字符，使用模运算实现循环
            unsigned char shift = (i % 256);        // 位置相关的偏移量

            // 加密公式：原字符 + 密钥字符 + 位置偏移，结果取模256
            result.push_back(static_cast<char>((c + k + shift) % 256)); 
        }

        return result;
    }

    //移位解密算法
    std::string AesEncrypt::ShiftDecrypt(const std::string& input, const std::string& key) const {
        std::string result;
        result.reserve(input.size()); // 预先分配空间

        for (size_t i = 0; i < input.size(); ++i) {
            unsigned char c = input[i];
            unsigned char k = key[i % key.size()];
            unsigned char shift = (i % 256);

            // 解密公式：加密字符 - 密钥字符 - 位置偏移, +512避免负数，结果取模256
            result.push_back(static_cast<char>((c - k - shift + 512) % 256)); // 加512确保结果为正数
        }

        return result;
    }


    //加密主函数，实现双重加密机制
    bool AesEncrypt::Encrypt(const std::string& data, std::string& ciphertext) {
        try {
            //加密前检查输入数据是否为空
            if (data.empty()) {
                LOG_ERROR("Input data is empty, encryption failed.");
                return false;
            }

            //1.生成随机会话密钥,每次加密都使用不同的会话密钥，增强安全性
            std::string session_key = GenerateRandomBytes(KEY_LENGTH);

            //2.使用移位加密算法加密数据
            std::string shift_encrypted = ShiftEncrypt(data, session_key);

            //3.使用主密钥加密会话密钥
            std::string encrypted_key = ShiftEncrypt(session_key, master_key_);

            //4.将加密后的会话密钥和加密后的数据组合成一个字符串，格式为：encrypted_session_key+shift_encrypted
            std::string combined = encrypted_key + shift_encrypted;

            //5.对组合后的字符串进行Base64编码，得到最终的密文
            ciphertext = Base64Encode(combined);

            return true;

        } catch(const std::exception& e) {
            LOG_ERROR("Encryption failed: {}", e.what());
            return false;
        }
    }

    //解密主函数，实现双重解密机制
    bool AesEncrypt::Decrypt(const std::string& encrypted_data, std::string& plaintext) {
        try {
            //解密前检查输入数据是否为空
            if (encrypted_data.empty()) {
                LOG_ERROR("Input encrypted data is empty, decryption failed.");
                return false;
            }

            //1.对输入的密文进行Base64解码，得到组合后的字符串
            std::string decoded = Base64Decode(encrypted_data);
            // 立即检查解码结果
            if (decoded.empty()) {
                LOG_ERROR("Base64 decode failed or resulted in empty data.");
                return false;
           }

            //2.验证数据长度
            if (decoded.size() < KEY_LENGTH) {
                LOG_ERROR("Decoded data is too short to contain a valid encrypted key.");
                return false;
            }

            //3.分离加密的密钥和数据
            std::string encrypted_key = decoded.substr(0, KEY_LENGTH);
            std::string shift_encrypted = decoded.substr(KEY_LENGTH);

            //4.使用主密钥解密会话密钥
            std::string session_key = ShiftDecrypt(encrypted_key, master_key_);

            //5.使用解密后的会话密钥解密数据
            plaintext = ShiftDecrypt(shift_encrypted, session_key);

            return true;

        } catch(const std::exception& e) {
            LOG_ERROR("Decryption failed: {}", e.what());
            return false;
        }
    }


    // 从配置文件中获取主密钥的函数
    std::string AesEncrypt::getMasterKeyFromConfig() {
        std::ifstream config_file("../config/master_key.json");
        if (!config_file.is_open()) {
            LOG_ERROR("无法打开主密钥配置文件");
            throw std::runtime_error("无法打开主密钥配置文件");
        }

        try {
            nlohmann::json config;
            config_file >> config;
            if (config.contains("master_key")) {
                return config["master_key"].get<std::string>();
            } else {
                LOG_ERROR("主密钥配置文件中缺少 'master_key' 字段");
                throw std::runtime_error("主密钥配置文件中缺少 'master_key' 字段");
            }
        } catch (const std::exception& e) {
            LOG_ERROR("解析主密钥配置文件时出错: {}", e.what());
            throw std::runtime_error("解析主密钥配置文件时出错");
        }

    }

} // namespace cookrpc