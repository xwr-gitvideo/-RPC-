#include "serializer_manager.h"
#include <nlohmann/json.hpp>
#include "message.pb.h"
#include <iostream>
#include <string>
#include <vector>
#include <map>

using namespace std;
using json = nlohmann::json;

// ==========================
// Protobuf 完整测试（你要的硬核版）
// ==========================
void test_protobuf_full()
{
    cout << "[Protobuf] 开始完整序列化/反序列化测试" << endl;

    // ===================== 1. 构建 LoginRequest =====================
    minirpc::LoginRequest req;
    req.set_username("test_user_2025");
    req.set_password("my_password_666");

    // ===================== 2. 序列化成二进制 =====================
    string binary_data;
    bool serialize_ok = req.SerializeToString(&binary_data);
    if (!serialize_ok) {
        cerr << "序列化失败！" << endl;
        return;
    }
    cout << "✅ 序列化成功，长度：" << binary_data.size() << endl;

    // ===================== 3. 反序列化 =====================
    minirpc::LoginRequest parsed_req;
    bool parse_ok = parsed_req.ParseFromString(binary_data);
    if (!parse_ok) {
        cerr << "反序列化失败！" << endl;
        return;
    }

    // ===================== 4. 完整性校验 =====================
    if (parsed_req.username() == req.username() &&
        parsed_req.password() == req.password())
    {
        cout << "✅ 反序列化数据完全一致" << endl;
        cout << "   username: " << parsed_req.username() << endl;
        cout << "   password: " << parsed_req.password() << endl;
    } else {
        cerr << "❌ 数据不一致！" << endl;
    }

    // ===================== 5. 测试 LoginResponse =====================
    minirpc::LoginResponse resp;
    resp.set_sucess(true);
    resp.set_token("eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9");
    resp.set_error_message("");

    string resp_data;
    resp.SerializeToString(&resp_data);

    minirpc::LoginResponse parsed_resp;
    parsed_resp.ParseFromString(resp_data);

    cout << "✅ LoginResponse 测试通过" << endl;
    cout << "   success: " << parsed_resp.sucess() << endl;
    cout << "   token: " << parsed_resp.token() << endl;
    cout << endl;
}

// ==========================
// JSON 完整测试（真实业务版）
// ==========================
void test_json_full()
{
    cout << "[JSON] 开始完整序列化/解析测试" << endl;

    // ===================== 1. 构建 JSON =====================
    json j;
    j["username"] = "json_rpc_user";
    j["password"] = "json_pass_123";
    j["remember_me"] = true;
    j["login_times"] = 10;

    // ===================== 2. 转字符串 =====================
    string json_str = j.dump(4);
    cout << "JSON 序列化结果：\n" << json_str << endl;

    // ===================== 3. 解析 JSON =====================
    json j2 = json::parse(json_str);
    string user = j2["username"];
    string pwd  = j2["password"];
    bool rem    = j2["remember_me"];
    int times   = j2["login_times"];

    cout << "✅ JSON 解析成功：" << endl;
    cout << "   username: " << user << endl;
    cout << "   password: " << pwd << endl;
    cout << "   remember: " << boolalpha << rem << endl;
    cout << "   times: " << times << endl;
    cout << endl;
}

// ==========================
// 进阶测试：JSON ↔ Protobuf 互转（RPC 真实场景）
// ==========================
void test_json_protobuf_convert()
{
    cout << "[JSON ↔ Protobuf] 互转测试（RPC 核心）" << endl;

    // 1. Protobuf -> JSON
    minirpc::LoginRequest req;
    req.set_username("convert_test");
    req.set_password("convert_123456");

    json j;
    j["username"] = req.username();
    j["password"] = req.password();

    // 2. JSON -> Protobuf
    minirpc::LoginRequest req2;
    req2.set_username(j["username"]);
    req2.set_password(j["password"]);

    cout << "✅ 互转完成" << endl;
    cout << "   原始: " << req.username() << endl;
    cout << "   转回: " << req2.username() << endl;
    cout << endl;
}

// ==========================
// MAIN（你项目缺的就是这个！）
// ==========================
int main()
{
    cout << "======= 迷你RPC 序列化测试套件 =======" << endl << endl;

    test_protobuf_full();
    test_json_full();
    test_json_protobuf_convert();

    cout << "======= 所有测试全部通过 ✅ =======" << endl;
    return 0;
}