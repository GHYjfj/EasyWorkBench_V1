#include "crow_all.h"
#include <unordered_set>
#include <mutex>
#include <iostream>

std::unordered_set<crow::websocket::connection*> clients;
std::mutex mtx;

void on_open(crow::websocket::connection& conn) {
    std::lock_guard<std::mutex> lock(mtx);
    clients.insert(&conn);
    std::cout << "[Message Service] WS connected\n";
}

void on_message(crow::websocket::connection& conn, const std::string& data, uint64_t) {
    std::lock_guard<std::mutex> lock(mtx);
    std::cout << "[Message Service] Received: " << data << "\n";

    for (auto c : clients) {
        c->send_text("[Broadcast] " + data);
    }
}

void on_close(crow::websocket::connection& conn, const std::string&, uint64_t) {
    std::lock_guard<std::mutex> lock(mtx);
    clients.erase(&conn);
    std::cout << "[Message Service] WS closed\n";
}

int main() {
    crow::SimpleApp app;

    CROW_ROUTE(app, "/ping")
        ([]() {
        return "Message Service OK";
            });

    //  ¾É°æ Crow ±ØÐëÐ´³É websocket(&app)
    CROW_ROUTE(app, "/ws")
        .websocket(&app)
        .onopen(on_open)
        .onmessage(on_message)
        .onclose(on_close);

    std::cout << "[Message Service] started at ws://localhost:5003/ws\n";
    app.port(5003).multithreaded().run();
}
