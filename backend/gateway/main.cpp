#include "crow_all.h"
#include "json.hpp"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <ctime>

using json = nlohmann::json;
namespace fs = std::filesystem;

const std::string STORAGE_ROOT = "file-store";

// --------------------
// 用户数据管理
// --------------------
json load_users() {
    std::ifstream in("users.json");
    if (!in.is_open()) return json::array();
    json j; in >> j;
    return j;
}

void save_users(const json& data) {
    std::ofstream out("users.json");
    out << data.dump(4);
}

// --------------------
// 文件夹管理
// --------------------
void ensure_user_dir(const std::string& username) {
    fs::path dir = fs::path(STORAGE_ROOT) / username;
    if (!fs::exists(dir)) fs::create_directories(dir);
}

// --------------------
// 文件列表
// --------------------
json list_files(const std::string& username) {
    ensure_user_dir(username);
    json files = json::array();
    for (auto& p : fs::directory_iterator(fs::path(STORAGE_ROOT) / username)) {
        if (fs::is_regular_file(p)) files.push_back(p.path().filename().string());
    }
    return files;
}

// --------------------
// 主函数
// --------------------
int main() {
    crow::SimpleApp app;

    // 1. Gateway 健康检查
    CROW_ROUTE(app, "/ping")([]() { return "Gateway OK"; });

    // 2. 用户注册
    CROW_ROUTE(app, "/register").methods(crow::HTTPMethod::Post)([](const crow::request& req) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return crow::response(400, "Invalid JSON"); }

        if (!body.contains("username") || !body.contains("password"))
            return crow::response(400, "Missing fields");

        std::string username = body["username"];
        std::string password = body["password"];

        json users = load_users();
        for (auto& u : users)
            if (u["username"] == username)
                return crow::response(409, "Username exists");

        users.push_back({ {"username", username}, {"password", password} });
        save_users(users);
        return crow::response(200, "Register OK");
        });

    // 3. 用户登录
    CROW_ROUTE(app, "/login").methods(crow::HTTPMethod::Post)([](const crow::request& req) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return crow::response(400, "Invalid JSON"); }

        if (!body.contains("username") || !body.contains("password"))
            return crow::response(400, "Missing fields");

        std::string username = body["username"];
        std::string password = body["password"];

        json users = load_users();
        bool ok = false;
        for (auto& u : users)
            if (u["username"] == username && u["password"] == password) { ok = true; break; }

        if (!ok) return crow::response(401, "Wrong credentials");

        json resp;
        resp["status"] = "ok";
        resp["token"] = username + "_token_" + std::to_string(time(nullptr));
        return crow::response(resp.dump());
        });

    // 4. 文件列表（直接用本地逻辑，不请求 file-service）
    CROW_ROUTE(app, "/files").methods(crow::HTTPMethod::Get)([](const crow::request& req) {
        auto username = req.url_params.get("username");
        if (!username) return crow::response(400, "Missing username");
        json files = list_files(username);
        return crow::response(files.dump());
        });

    // 5. 文件上传
    CROW_ROUTE(app, "/upload").methods(crow::HTTPMethod::Post)([](const crow::request& req) {
        auto username = req.url_params.get("username");
        auto filename = req.url_params.get("filename");
        if (!username || !filename) return crow::response(400, "Missing username or filename");

        ensure_user_dir(username);
        fs::path file_path = fs::path(STORAGE_ROOT) / username / filename;
        std::ofstream out(file_path, std::ios::binary);
        out << req.body;
        out.close();

        return crow::response(200, "Upload OK");
        });

    // 6. 文件下载
    CROW_ROUTE(app, "/download").methods(crow::HTTPMethod::Get)([](const crow::request& req) {
        auto username = req.url_params.get("username");
        auto filename = req.url_params.get("filename");
        if (!username || !filename) return crow::response(400, "Missing username or filename");

        fs::path file_path = fs::path(STORAGE_ROOT) / username / filename;
        if (!fs::exists(file_path)) return crow::response(404, "File not found");

        std::ifstream in(file_path, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        return crow::response(ss.str());
        });

    std::cout << "[Gateway Service] Running at http://localhost:5000\n";
    app.port(5000).multithreaded().run();
}
