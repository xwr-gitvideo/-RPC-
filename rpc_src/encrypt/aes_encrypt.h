#pragma once

#include <string>
#include <vector>
#include <memory>

namespace cookrpc {

    class AesEncrypt {
    public:
        // 单例模式
        static AesEncrypt& getInstance();

        // 加密数据,data:待加密数据，ciphertext:加密后的密文
        bool Encrypt(const std::string& data, std::string& ciphertext);

        // 解密数据，encrypted_data:待解密数据，plaintext:解密后的明文
        bool Decrypt(const std::string& encrypted_data, std::string& plaintext);

        // 禁止复制和移动
        AesEncrypt(const AesEncrypt&) = delete;
        AesEncrypt& operator=(const AesEncrypt&) = delete;
        AesEncrypt(AesEncrypt&&) = delete;
        AesEncrypt& operator=(AesEncrypt&&) = delete;

    private:
        AesEncrypt() = default;
        ~AesEncrypt() = default;

        // Base64 编码和解码
        std::string Base64Encode(const std::string& input) const;
        std::string Base64Decode(const std::string& input) const;

        // 移位加密和解密 (input:待加密/解密数据，key:加密/解密密钥)
        std::string ShiftEncrypt(const std::string& input, const std::string& key) const;
        std::string ShiftDecrypt(const std::string& input, const std::string& key) const;

        // 从配置文件中获取主密钥的函数
        static std::string getMasterKeyFromConfig(); 

    private:
        std::string master_key_;                  //主密钥，用于加密会话密钥
        static constexpr size_t KEY_LENGTH = 32;  //会话密钥长度，AES-256 需要 32 字节的密钥
        static constexpr size_t BLOCK_SIZE = 16;  //加密块大小，AES 为 16 字节

    };

} // namespace cookrpc