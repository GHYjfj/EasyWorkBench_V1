#include "crow_all.h"
#include "json.hpp"
#include <fstream>
#include <filesystem>
#include <iostream>

using json = nlohmann::json;
namespace fs = std::filesystem;

const std::string STORAGE_ROOT = "file-store";

// ------------------------------
// 辅助函数：确保用户目录存在
// ------------------------------
void ensure_user_dir(const std::string& username) {
    fs::path dir = fs::path(STORAGE_ROOT) / username;
    if (!fs::exists(dir)) {
        fs::create_directories(dir);
    }
}

// ------------------------------
// 获取用户文件列表
// ------------------------------
json list_files(const std::string& username) {
    ensure_user_dir(username);
    json files = json::array();
    for (auto& p : fs::directory_iterator(fs::path(STORAGE_ROOT) / username)) {
        if (fs::is_regular_file(p)) {
            files.push_back(p.path().filename().string());
        }
    }
    return files;
}

// ------------------------------
// 主程序入口
// ------------------------------
int main() {
    crow::SimpleApp app;

    // GET /ping
    CROW_ROUTE(app, "/ping")([]() { return "File Service OK"; });

    // GET /files?username=xxx
    CROW_ROUTE(app, "/files")
        ([](const crow::request& req) {
        auto username = req.url_params.get("username");
        if (!username) return crow::response(400, "Missing username");
        json files = list_files(username);
        return crow::response(files.dump());
            });

    // GET /download?username=xxx&filename=yyy
    CROW_ROUTE(app, "/download")
        ([](const crow::request& req) {
        auto username = req.url_params.get("username");
        auto filename = req.url_params.get("filename");
        if (!username || !filename)
            return crow::response(400, "Missing username or filename");

        fs::path file_path = fs::path(STORAGE_ROOT) / username / filename;
        if (!fs::exists(file_path))
            return crow::response(404, "File not found");

        std::ifstream in(file_path, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        return crow::response(ss.str());
            });

    // POST /upload?username=xxx&filename=yyy
    CROW_ROUTE(app, "/upload").methods("POST"_method)
        ([](const crow::request& req) {
        auto username = req.url_params.get("username");
        auto filename = req.url_params.get("filename");
        if (!username || !filename)
            return crow::response(400, "Missing username or filename");

        ensure_user_dir(username);
        fs::path file_path = fs::path(STORAGE_ROOT) / username / filename;

        std::ofstream out(file_path, std::ios::binary);
        out << req.body;
        out.close();

        return crow::response(200, "File uploaded");
            });

    std::cout << "[File Service] started at http://localhost:5002\n";
    app.port(5002).multithreaded().run();
}
