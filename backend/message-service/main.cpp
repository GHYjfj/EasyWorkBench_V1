#include "crow.h"
#include "crow/middlewares/cors.h"
#include "json.hpp"
#include <unordered_set>
#include <mutex>
#include <iostream>

std::unordered_set<crow::websocket::connection*> clients;
std::mutex mtx;

// --------------- WebSocket Hooks -----------------

void on_open(crow::websocket::connection& conn) {
    std::lock_guard<std::mutex> lock(mtx);
    clients.insert(&conn);
    std::cout << "[Message Service] WS connected\n";
}

void on_message(crow::websocket::connection& conn, const std::string& data, uint64_t) {
    std::lock_guard<std::mutex> lock(mtx);
    std::cout << "[Message Service] Received: " << data << "\n";

    // 广播消息
    for (auto* c : clients) {
        if (c != nullptr)
            c->send_text("[Broadcast] " + data);
    }
}

void on_close(crow::websocket::connection& conn, const std::string&, uint64_t) {
    std::lock_guard<std::mutex> lock(mtx);
    clients.erase(&conn);
    std::cout << "[Message Service] WS closed\n";
}

// ---------------- Main ---------------------------

int main() {
    crow::App<crow::CORSHandler> app;

    // ---- WebSocket 默认不能跨域，手动加 CORS ----
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*")
        .headers("Content-Type")
        .methods("GET"_method, "POST"_method, "OPTIONS"_method);

    // 普通 HTTP 测试
    CROW_ROUTE(app, "/ping")([] {
        return "Message Service OK";
        });

    // WebSocket
    CROW_WEBSOCKET_ROUTE(app, "/ws")
        .onopen(on_open)
        .onmessage(on_message)
        .onclose(on_close);

    std::cout << "[Message Service] started at ws://localhost:5003/ws\n";
    app.port(5003).multithreaded().run();
}
