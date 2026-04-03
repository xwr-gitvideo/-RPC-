#include "rpc_protocol.h"
#include "log_manager.h"
#include <cassert>
#include <string>
#include <cstring>

using namespace cookrpc;

// 测试 RpcRequest 序列化和反序列化
void TestRpcRequest() {
    LOG_INFO("=== Testing RpcRequest ===");

    // 1. 创建请求
    RpcRequest request;
    request.setSequenceId(12345);
    request.setServiceName("UserService");
    request.setMethodName("Login");
    request.setPayload(R"({"username":"alice","password":"123456"})");

    // 2. 序列化
    std::string serialized;
    assert(request.Serialize(serialized));
    LOG_INFO("Serialized request size: {} bytes", serialized.size());

    // 3. 反序列化
    RpcRequest decoded;
    assert(decoded.Deserialize(serialized));

    // 4. 验证数据
    assert(decoded.getSequenceId() == 12345);
    assert(decoded.getServiceName() == "UserService");
    assert(decoded.getMethodName() == "Login");
    assert(decoded.getPayload() == R"({"username":"alice","password":"123456"})");

    LOG_INFO("✅ RpcRequest test passed");
}

// 测试 RpcResponse 序列化和反序列化（成功场景）
void TestRpcResponse() {
    LOG_INFO("=== Testing RpcResponse ===");

    // 1. 创建成功响应
    RpcResponse response;
    response.setSequenceId(12345);
    response.setErrorCode(0);  // 这里直接用 0，不用 ErrorCode
    response.setErrorMessage("");
    response.setResultData(R"({"status":"success","token":"abc123"})");

    // 2. 序列化
    std::string serialized;
    assert(response.Serialize(serialized));
    LOG_INFO("Serialized response size: {} bytes", serialized.size());

    // 3. 反序列化
    RpcResponse decoded;
    assert(decoded.Deserialize(serialized));

    // 4. 验证数据
    assert(decoded.getSequenceId() == 12345);
    assert(decoded.getErrorCode() == 0);
    assert(decoded.getResultData() == R"({"status":"success","token":"abc123"})");
    assert(decoded.getErrorMessage().empty());

    LOG_INFO("✅ RpcResponse test passed");
}

// 测试错误响应场景
void TestErrorResponse() {
    LOG_INFO("=== Testing Error Response ===");

    // 1. 创建错误响应
    RpcResponse response;
    response.setSequenceId(99999);
    response.setErrorCode(1); // 直接用 1 代替错误
    response.setErrorMessage("Service 'UserService' not found");
    response.setResultData("");

    // 2. 序列化
    std::string serialized;
    assert(response.Serialize(serialized));

    // 3. 反序列化
    RpcResponse decoded;
    assert(decoded.Deserialize(serialized));

    // 4. 验证数据
    assert(decoded.getErrorCode() == 1);
    assert(decoded.getErrorMessage() == "Service 'UserService' not found");
    assert(decoded.getResultData().empty());
    assert(decoded.getSequenceId() == 99999);

    LOG_INFO("Error code: {}, message: {}", decoded.getErrorCode(), decoded.getErrorMessage());
    LOG_INFO("✅ Error response test passed");
}

// 测试魔数校验（非法魔数场景）
void TestMagicNumberValidation() {
    LOG_INFO("=== Testing Magic Number Validation ===");

    // 1. 构造一个魔数错误的请求包
    RpcRequest request;
    request.setSequenceId(11111);
    request.setServiceName("TestService");
    request.setMethodName("TestMethod");
    request.setPayload("test_payload");

    std::string serialized;
    assert(request.Serialize(serialized));

    // 2. 修改魔数为非法值
    uint32_t bad_magic = 0x87654321;
    std::memcpy(&serialized[0], &bad_magic, sizeof(bad_magic));

    // 3. 反序列化应该失败
    RpcRequest decoded;
    assert(!decoded.Deserialize(serialized));
    LOG_INFO("✅ Invalid magic number correctly rejected");

    // 4. 测试数据长度不足场景
    std::string short_data(4, 0x00); // 长度远小于RpcHeader
    assert(!decoded.Deserialize(short_data));
    LOG_INFO("✅ Short data correctly rejected");

    LOG_INFO("✅ Magic number validation test passed");
}

/*
// 主函数：执行所有测试
int main() {
    LOG_INFO("=== Starting RPC Protocol Unit Tests ===");

    TestRpcRequest();
    TestRpcResponse();
    TestErrorResponse();
    TestMagicNumberValidation();

    LOG_INFO("=== All RPC Protocol Tests Passed! 🎉 ===");
    return 0;
}

*/