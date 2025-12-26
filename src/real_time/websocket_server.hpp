#pragma once

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <iostream>
#include <set>
#include <string>
#include <mutex>

class WsServer {
public:
    using server_t = websocketpp::server<websocketpp::config::asio>;
    using connection_hdl = websocketpp::connection_hdl;
    using message_ptr = server_t::message_ptr;

    WsServer()
    {
        // Reduce logging noise (optional)
        m_server.clear_access_channels(websocketpp::log::alevel::all);
        m_server.clear_error_channels(websocketpp::log::elevel::all);

        m_server.init_asio();
        m_server.set_reuse_addr(true);

        m_server.set_open_handler([this](connection_hdl hdl) {
            on_open(hdl);
        });

        m_server.set_close_handler([this](connection_hdl hdl) {
            on_close(hdl);
        });

        m_server.set_message_handler([this](connection_hdl hdl, message_ptr msg) {
            on_message(hdl, msg);
        });
    }

    void set_new_message_callback(const std::function<void(const std::string&)>& on_new_message_callback)
    {
        m_on_new_message_callback = on_new_message_callback;
    }

    void listen(uint16_t port) {
        m_server.listen(port);
        m_server.start_accept();
        std::cout << "WebSocket server listening on port " << port << "\n";
    }

    void run() {
        // Blocking loop
        m_server.run();
    }

    // Optional: broadcast a text message to all connected clients
    void broadcast_text(const std::string& text) {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto const& hdl : m_connections) {
            websocketpp::lib::error_code ec;
            m_server.send(hdl, text, websocketpp::frame::opcode::text, ec);
            if (ec) {
                std::cerr << "Broadcast send error: " << ec.message() << "\n";
            }
        }
    }

private:
    // For storing connection_hdl in a set
    using conn_set = std::set<connection_hdl, std::owner_less<connection_hdl>>;

    void on_open(connection_hdl hdl) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_connections.insert(hdl);
        }

        try {
            auto con = m_server.get_con_from_hdl(hdl);
            std::cout << "[open] " << con->get_remote_endpoint() << "\n";
        } catch (...) {
            std::cout << "[open] (remote endpoint unavailable)\n";
        }
    }

    void on_close(connection_hdl hdl) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_connections.erase(hdl);
        }
        std::cout << "[close] client disconnected\n";
    }

    void on_message(connection_hdl hdl, message_ptr msg) {
        const std::string payload = msg->get_payload();

        // Identify sender (best-effort)
        std::string who = "client";
        try {
            auto con = m_server.get_con_from_hdl(hdl);
            who = con->get_remote_endpoint();
        } catch (...) {}
        
        m_on_new_message_callback(payload);
        std::cout << "[message] from " << who
                  << " opcode=" << (msg->get_opcode() == websocketpp::frame::opcode::text ? "text" : "binary")
                  << " size=" << payload.size()
                  << " payload=\"" << payload << "\"\n";

        // Reply to sender (ACK)
        websocketpp::lib::error_code ec;
        m_server.send(hdl, "ACK: " + payload, websocketpp::frame::opcode::text, ec);
        if (ec) {
            std::cerr << "Send error: " << ec.message() << "\n";
        }
    }

private:
    server_t m_server;
    conn_set m_connections;
    std::mutex m_mutex;
    std::function<void(const std::string&)> m_on_new_message_callback;

};
