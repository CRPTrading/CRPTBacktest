#pragma once

#include "websocket_server.hpp"
#pragma once

#include <thread>
#include <queue>

namespace CRPT::Realtime
{
    class Gateway
    {
    public:
        Gateway(WsServer& server, uint16_t port): 
            m_port(port),
            m_server(server)
        {
        }

        void SendMessage(const std::string &message)
        {
            std::cout << "Sending: " << message << '\n';
            m_server.broadcast_text(message);
        }

        void Run()
        {
            m_server.listen(m_port);
            m_worker = std::thread([this]()
                                   { this->m_server.run(); });
            m_worker.detach();
        }

    private:
        uint16_t m_port{9000};
        std::thread m_worker;
        WsServer& m_server;
    };
}