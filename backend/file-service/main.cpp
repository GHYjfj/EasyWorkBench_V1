#include "crow.h"
#include "crow/middlewares/cors.h"
#include "json.hpp"
#include <fstream>
#include <filesystem>
#include <iostream>

using json = nlohmann::json;
namespace fs = std::filesystem;

const std::string STORAGE_ROOT = "file-store";

// ------------------------------
// 确保用户目录存在
// ------------------------------
void ensure_user_dir(const std::string& username) {
    fs::path dir = fs::path(STORAGE_ROOT) / username;
    if (!fs::exists(dir))
        fs::create_directories(dir);
}

// ------------------------------
// 列出用户文件
// ------------------------------
json list_files(const std::string& username) {
    ensure_user_dir(username);

    json files = json::array();
    fs::path user_dir = fs::path(STORAGE_ROOT) / username;

    for (auto& p : fs::directory_iterator(user_dir)) {
        if (fs::is_regular_file(p))
            files.push_back(p.path().filename().string());
    }

    return files;
}

// ------------------------------
// 主程序
// ------------------------------
int main() {
    crow::App<crow::CORSHandler> app;

    // ---- CORS 设置 -------------------------------------------------
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors
        .global()
        .origin("*")
        .headers("Content-Type")
        .methods("GET"_method, "POST"_method, "OPTIONS"_method)
        .allow_credentials();

    std::cout << "[File Service] Running at http://localhost:5002\n";

    // ------------------------------
    // 测试接口
    // ------------------------------
    CROW_ROUTE(app, "/ping")([] {
        return crow::response(200, "File Service OK");
        });

    // ------------------------------
    // GET /files?username=xxx
    // ------------------------------
    CROW_ROUTE(app, "/files")([](const crow::request& req) {
        auto username = req.url_params.get("username");
        if (!username)
            return crow::response(400, "Missing username");

        json files = list_files(username);
        return crow::response(200, files.dump());
        });

    // ------------------------------
    // 下载文件：GET /download?username=&filename=
    // ------------------------------
    CROW_ROUTE(app, "/download")([](const crow::request& req) {
        auto username = req.url_params.get("username");
        auto filename = req.url_params.get("filename");

        if (!username || !filename)
            return crow::response(400, "Missing username or filename");

        fs::path file_path = fs::path(STORAGE_ROOT) / username / filename;
        if (!fs::exists(file_path))
            return crow::response(404, "File not found");

        // 读取文件
        std::ifstream in(file_path, std::ios::binary);
        if (!in.is_open())
            return crow::response(500, "Cannot open file");

        std::ostringstream ss;
        ss << in.rdbuf();
        std::string data = ss.str();

        auto res = crow::response(200);
        res.set_header("Content-Type", "application/octet-stream");
        res.body = data;
        return res;
        });

    // ------------------------------
    // 上传文件：POST /upload?username=&filename=
    // ------------------------------
    CROW_ROUTE(app, "/upload").methods("POST"_method)
        ([](const crow::request& req) {
        auto username = req.url_params.get("username");
        auto filename = req.url_params.get("filename");

        if (!username || !filename)
            return crow::response(400, "Missing username or filename");

        ensure_user_dir(username);

        fs::path file_path = fs::path(STORAGE_ROOT) / username / filename;

        std::ofstream out(file_path, std::ios::binary);
        if (!out.is_open())
            return crow::response(500, "Write error");

        out << req.body;
        out.close();

        return crow::response(200, "File uploaded");
            });

    // ------------------------------
    // 启动服务
    // ------------------------------
    app.port(5002).multithreaded().run();
}
