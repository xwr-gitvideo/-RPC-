#include "aes_encrypt.h"
#include <iostream>
#include <string>
#include <vector>
#include <cassert>
#include <chrono>

using namespace cookrpc;

// 测试函数声明
bool TestBasicEncryptionDecryption();
bool TestEmptyData();
bool TestLongData();
bool TestSpecialCharacters();
bool TestPerformance();
bool TestErrorCases();

/*
int main() {
    std::cout << "=== AesEncrypt 单元测试开始 ===\n" << std::endl;
    
    int passed = 0;
    int total = 0;
    
    // 测试1: 基本加密解密
    total++;
    std::cout << "测试1: 基本加密解密... ";
    if (TestBasicEncryptionDecryption()) {
        std::cout << "✓ 通过" << std::endl;
        passed++;
    } else {
        std::cout << "✗ 失败" << std::endl;
    }
    
    // 测试2: 空数据
    total++;
    std::cout << "测试2: 空数据处理... ";
    if (TestEmptyData()) {
        std::cout << "✓ 通过" << std::endl;
        passed++;
    } else {
        std::cout << "✗ 失败" << std::endl;
    }
    
    // 测试3: 长数据
    total++;
    std::cout << "测试3: 长数据加密... ";
    if (TestLongData()) {
        std::cout << "✓ 通过" << std::endl;
        passed++;
    } else {
        std::cout << "✗ 失败" << std::endl;
    }
    
    // 测试4: 特殊字符
    total++;
    std::cout << "测试4: 特殊字符处理... ";
    if (TestSpecialCharacters()) {
        std::cout << "✓ 通过" << std::endl;
        passed++;
    } else {
        std::cout << "✗ 失败" << std::endl;
    }
    
    // 测试5: 性能测试
    total++;
    std::cout << "测试5: 性能测试... ";
    if (TestPerformance()) {
        std::cout << "✓ 通过" << std::endl;
        passed++;
    } else {
        std::cout << "✗ 失败" << std::endl;
    }
    
    // 测试6: 错误情况
    total++;
    std::cout << "测试6: 错误情况处理... ";
    if (TestErrorCases()) {
        std::cout << "✓ 通过" << std::endl;
        passed++;
    } else {
        std::cout << "✗ 失败" << std::endl;
    }
    
    std::cout << "\n=== 测试结果 ===" << std::endl;
    std::cout << "通过: " << passed << "/" << total << std::endl;
    
    if (passed == total) {
        std::cout << "✓ 所有测试通过！" << std::endl;
        return 0;
    } else {
        std::cout << "✗ 部分测试失败" << std::endl;
        return 1;
    }
}
*/

// 测试1: 基本加密解密
bool TestBasicEncryptionDecryption() {
    try {
        auto& encryptor = AesEncrypt::getInstance();
        
        std::string original = "Hello, World! This is a test message for encryption.";
        std::string ciphertext;
        std::string plaintext;
        
        // 加密
        if (!encryptor.Encrypt(original, ciphertext)) {
            std::cerr << "加密失败" << std::endl;
            return false;
        }
        
        std::cout << "\n    原始数据: " << original << std::endl;
        std::cout << "    密文(Base64): " << ciphertext << std::endl;
        
        // 解密
        if (!encryptor.Decrypt(ciphertext, plaintext)) {
            std::cerr << "解密失败" << std::endl;
            return false;
        }
        
        std::cout << "    解密后数据: " << plaintext << std::endl;
        
        // 验证
        if (original != plaintext) {
            std::cerr << "数据不一致: 原始=" << original << ", 解密后=" << plaintext << std::endl;
            return false;
        }
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "异常: " << e.what() << std::endl;
        return false;
    }
}

// 测试2: 空数据
bool TestEmptyData() {
    try {
        auto& encryptor = AesEncrypt::getInstance();
        
        std::string empty_data = "";
        std::string ciphertext;
        std::string plaintext;
        
        // 加密空数据应该返回false
        if (encryptor.Encrypt(empty_data, ciphertext)) {
            std::cerr << "空数据加密应该返回false" << std::endl;
            return false;
        }
        
        // 解密空数据应该返回false
        if (encryptor.Decrypt("", plaintext)) {
            std::cerr << "空密文解密应该返回false" << std::endl;
            return false;
        }
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "异常: " << e.what() << std::endl;
        return false;
    }
}

// 测试3: 长数据
bool TestLongData() {
    try {
        auto& encryptor = AesEncrypt::getInstance();
        
        // 生成1KB的数据
        std::string long_data(1024, 'A');
        for (size_t i = 0; i < long_data.size(); ++i) {
            long_data[i] = static_cast<char>('A' + (i % 26));
        }
        
        std::string ciphertext;
        std::string plaintext;
        
        // 加密
        if (!encryptor.Encrypt(long_data, ciphertext)) {
            std::cerr << "长数据加密失败" << std::endl;
            return false;
        }
        
        // 解密
        if (!encryptor.Decrypt(ciphertext, plaintext)) {
            std::cerr << "长数据解密失败" << std::endl;
            return false;
        }
        
        // 验证
        if (long_data != plaintext) {
            std::cerr << "长数据不一致" << std::endl;
            return false;
        }
        
        std::cout << "\n    长数据测试: 1KB数据加密解密成功" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "异常: " << e.what() << std::endl;
        return false;
    }
}

// 测试4: 特殊字符
bool TestSpecialCharacters() {
    try {
        auto& encryptor = AesEncrypt::getInstance();
        
        // 包含各种特殊字符的数据
        std::string special_data = "!@#$%^&*()_+-=[]{}|;:,.<>?/~`\"'\\\n\t\r\x00\xFF";
        std::string ciphertext;
        std::string plaintext;
        
        // 加密
        if (!encryptor.Encrypt(special_data, ciphertext)) {
            std::cerr << "特殊字符加密失败" << std::endl;
            return false;
        }
        
        // 解密
        if (!encryptor.Decrypt(ciphertext, plaintext)) {
            std::cerr << "特殊字符解密失败" << std::endl;
            return false;
        }
        
        // 验证
        if (special_data != plaintext) {
            std::cerr << "特殊字符数据不一致" << std::endl;
            return false;
        }
        
        std::cout << "\n    特殊字符测试: 包含控制字符和特殊符号的数据加密解密成功" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "异常: " << e.what() << std::endl;
        return false;
    }
}

// 测试5: 性能测试
bool TestPerformance() {
    try {
        auto& encryptor = AesEncrypt::getInstance();
        
        // 生成100KB的数据
        std::string test_data(100 * 1024, 'X');
        for (size_t i = 0; i < test_data.size(); ++i) {
            test_data[i] = static_cast<char>('A' + (i % 26));
        }
        
        std::string ciphertext;
        std::string plaintext;
        
        // 记录加密时间
        auto start_encrypt = std::chrono::high_resolution_clock::now();
        
        if (!encryptor.Encrypt(test_data, ciphertext)) {
            std::cerr << "性能测试加密失败" << std::endl;
            return false;
        }
        
        auto end_encrypt = std::chrono::high_resolution_clock::now();
        
        // 记录解密时间
        auto start_decrypt = std::chrono::high_resolution_clock::now();
        
        if (!encryptor.Decrypt(ciphertext, plaintext)) {
            std::cerr << "性能测试解密失败" << std::endl;
            return false;
        }
        
        auto end_decrypt = std::chrono::high_resolution_clock::now();
        
        // 验证数据
        if (test_data != plaintext) {
            std::cerr << "性能测试数据不一致" << std::endl;
            return false;
        }
        
        // 计算时间
        auto encrypt_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            end_encrypt - start_encrypt);
        auto decrypt_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            end_decrypt - start_decrypt);
        
        // 计算压缩率（加密后大小/原始大小）
        double compression_ratio = (ciphertext.size() * 100.0) / test_data.size();
        
        std::cout << "\n    性能测试结果:" << std::endl;
        std::cout << "    数据大小: " << test_data.size() << " 字节" << std::endl;
        std::cout << "    密文大小: " << ciphertext.size() << " 字节" << std::endl;
        std::cout << "    加密时间: " << encrypt_time.count() << "ms" << std::endl;
        std::cout << "    解密时间: " << decrypt_time.count() << "ms" << std::endl;
        std::cout << "    大小比率: " << compression_ratio << "%" << std::endl;
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "异常: " << e.what() << std::endl;
        return false;
    }
}

// 测试6: 错误情况
bool TestErrorCases() {
    try {
        auto& encryptor = AesEncrypt::getInstance();
        
        std::string plaintext;
        
        // 测试1: 无效的Base64数据
        std::string invalid_base64 = "这不是有效的Base64数据!@#$";
        if (encryptor.Decrypt(invalid_base64, plaintext)) {
            std::cerr << "无效Base64数据解密应该返回false" << std::endl;
            return false;
        }
        
        // 测试2: 太短的密文
        std::string short_ciphertext = "abc"; // 太短，不够KEY_LENGTH
        if (encryptor.Decrypt(short_ciphertext, plaintext)) {
            std::cerr << "太短的密文解密应该返回false" << std::endl;
            return false;
        }
        
        // 测试3: 随机生成的无效密文 - 使用无效的Base64字符
        std::string random_data(100, 'q');  // 'q' 不是Base64有效字符
        if (encryptor.Decrypt(random_data, plaintext)) {
            std::cerr << "随机数据解密应该返回false" << std::endl;
            return false;
        }
        
        // 测试4: 有效的Base64但内容无效
        std::string valid_base64_but_invalid_content = "AAAAAA=="; // 有效的Base64但内容不是有效的加密数据
        if (encryptor.Decrypt(valid_base64_but_invalid_content, plaintext)) {
            std::cerr << "有效的Base64但无效内容应该返回false" << std::endl;
            return false;
        }
        
        std::cout << "\n    错误处理测试: 所有错误情况都正确处理" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "异常: " << e.what() << std::endl;
        return false;
    }
}