#include "crow.h"                    // 主头文件
#include "crow/middlewares/cors.h"   // CORS中间件
#include "json.hpp"
#include <fstream>
#include <iostream>
#include <filesystem>

using json = nlohmann::json;

// ------------------------------
// 加载用户 JSON 文件
// ------------------------------
json load_users()
{
    std::ifstream in("users.json");
    if (!in.is_open())
    {
        json empty = json::array();
        std::ofstream out("users.json");
        out << empty.dump(4);
        return empty;
    }

    json data;
    in >> data;
    return data;
}

// ------------------------------
// 保存用户 JSON 文件
// ------------------------------
void save_users(const json& data)
{
    std::ofstream out("users.json");
    out << data.dump(4);
}

// ------------------------------
// 主程序入口
// ------------------------------
int main()
{
    std::cout << "Working Dir: "
        << std::filesystem::current_path()
        << std::endl;

    crow::SimpleApp app;

    // ------------------------------
    // 测试路由
    // ------------------------------
    CROW_ROUTE(app, "/ping")
        ([]() {
        return "User Service OK";
            });

    // ------------------------------
    // GET /register
    // ------------------------------
    CROW_ROUTE(app, "/register").methods("GET"_method)
        ([]() {
        return "Use POST /register to create a new user";
            });

    // ------------------------------
    // POST /register
    // ------------------------------
    CROW_ROUTE(app, "/register").methods("POST"_method)
        ([](const crow::request& req) {

        // 1. Content-Type 必须为 application/json
        if (req.get_header_value("Content-Type").find("application/json") == std::string::npos)
        {
            return crow::response(400, "Content-Type must be application/json");
        }

        // 2. 解析 JSON
        json body;
        try
        {
            body = json::parse(req.body);
        }
        catch (...)
        {
            return crow::response(400, "Invalid JSON");
        }

        // 3. 检查字段
        if (!body.contains("username") || !body.contains("password"))
        {
            return crow::response(400, "Missing username or password");
        }

        std::string username = body["username"];
        std::string password = body["password"];

        // 4. 加载用户
        json users = load_users();

        // 5. 检查重复用户名
        for (auto& u : users)
        {
            if (u["username"] == username)
            {
                return crow::response(409, "Username already exists");
            }
        }

        // 6. 创建用户
        json new_user;
        new_user["username"] = username;
        new_user["password"] = password;

        users.push_back(new_user);
        save_users(users);

        return crow::response(200, "Register success");
            });

    // ------------------------------
    // POST /login
    // ------------------------------
    CROW_ROUTE(app, "/login").methods("POST"_method)
        ([](const crow::request& req) {

        json body;
        try {
            body = json::parse(req.body);
        }
        catch (...) {
            return crow::response(400, "Invalid JSON");
        }

        if (!body.contains("username") || !body.contains("password")) {
            return crow::response(400, "Missing username or password");
        }

        std::string username = body["username"];
        std::string password = body["password"];
        json users = load_users();

        bool ok = false;
        for (auto& u : users) {
            if (u["username"] == username && u["password"] == password) {
                ok = true;
                break;
            }
        }

        if (!ok)
            return crow::response(401, "{\"status\":\"fail\",\"reason\":\"wrong username or password\"}");

        // 简单 token
        std::string token = username + "_token_" + std::to_string(time(nullptr));

        json resp;
        resp["status"] = "ok";
        resp["token"] = token;

        return crow::response(resp.dump());
            });

    // ------------------------------
    // GET /users
    // ------------------------------
    CROW_ROUTE(app, "/users")
        ([]() {
        json users = load_users();
        return crow::response(users.dump());
            });

    std::cout << "[User Service] started at http://localhost:5001\n";
    app.port(5001).multithreaded().run();
}
