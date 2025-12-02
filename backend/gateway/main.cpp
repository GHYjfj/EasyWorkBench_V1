// backend/gateway/main.cpp
#include "crow.h"
#include "crow/middlewares/cors.h"
#include "json.hpp"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <ctime>

using json = nlohmann::json;
namespace fs = std::filesystem;

// ------------------------------
// 用户数据操作
// ------------------------------
json load_users() {
    if (!fs::exists("users.json")) {
        std::ofstream create("users.json");
        create << "[]";
    }

    std::ifstream in("users.json");
    json j;
    try { in >> j; }
    catch (...) { return json::array(); }

    if (!j.is_array()) return json::array();
    return j;
}

void save_users(const json& data) {
    std::ofstream out("users.json");
    out << data.dump(4);
}


// ------------------------------
// 主程序
// ------------------------------
int main() {
    crow::App<crow::CORSHandler> app;

    // ------------------------------
    // CORS 设置（由 CORSHandler 自动处理 OPTIONS）
    // ------------------------------
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors
        .global()
        .origin("*")
        .headers("Content-Type", "X-Custom-Header")
        .methods("POST"_method, "GET"_method, "OPTIONS"_method)
        .allow_credentials();

    std::cout << "[Gateway Service] Running at http://localhost:5000\n";

    // ------------------------------
    // 测试接口
    // ------------------------------
    CROW_ROUTE(app, "/ping")([] {
        return crow::response(200, "Gateway OK");
        });

    // ------------------------------
    // 注册接口 POST /register
    // ------------------------------
    CROW_ROUTE(app, "/register").methods("POST"_method)
        ([](const crow::request& req) {
        json body;

        // 解析 JSON
        try { body = json::parse(req.body); }
        catch (...) {
            return crow::response(400, "Invalid JSON");
        }

        if (!body.contains("username") || !body.contains("password"))
            return crow::response(400, "Missing fields");

        std::string username = body["username"];
        std::string password = body["password"];

        json users = load_users();

        // 检查是否存在
        for (auto& u : users)
            if (u["username"] == username)
                return crow::response(409, "Username exists");

        // 写入新用户
        users.push_back({
            {"username", username},
            {"password", password}
            });
        save_users(users);

        return crow::response(200, "Register OK");
            });


    // ------------------------------
    // 登录接口 POST /login
    // ------------------------------
    CROW_ROUTE(app, "/login").methods("POST"_method)
        ([](const crow::request& req) {
        json body;

        try { body = json::parse(req.body); }
        catch (...) {
            return crow::response(400, "Invalid JSON");
        }

        if (!body.contains("username") || !body.contains("password"))
            return crow::response(400, "Missing fields");

        std::string username = body["username"];
        std::string password = body["password"];

        json users = load_users();

        bool ok = false;
        for (auto& u : users)
            if (u["username"] == username && u["password"] == password) {
                ok = true;
                break;
            }

        if (!ok)
            return crow::response(401, "Wrong credentials");

        json resp;
        resp["status"] = "ok";
        resp["token"] = username + "_token_" + std::to_string(time(nullptr));

        return crow::response(200, resp.dump());
            });


    // ------------------------------
    // 列出所有用户 GET /users
    // ------------------------------
    CROW_ROUTE(app, "/users")
        ([] {
        json users = load_users();
        return crow::response(200, users.dump());
            });


    // ------------------------------
    // 启动服务
    // ------------------------------
    app.port(5000).multithreaded().run();
}
