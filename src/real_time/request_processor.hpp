#pragma once

#include "decoder.hpp"
#include "encoder.hpp"
#include "rt_simulation.hpp"

namespace CRPT::Realtime
{
    using namespace CRPT::Core;

    class RequestProcessor: public Encoder, public Decoder
    {
    public:
        RequestProcessor(MarketDataSimulationManager& marketDataManager, Gateway& gateway):
        Encoder(gateway),
        m_simulation(marketDataManager, 0, 0,
            [this](OrderPtr order){ this->OnExecutedOrder(order); },
            [this](OrderPtr order){ this->OnCancelledOrder(order); },
            [this](OrderPtr order){ this->OnRejectedOrder(order); },
            [this](OrderPtr order){ this->OnNewOrder(order); },
            [this](MDTradePtr mdTrade){ this->OnMDTrade(mdTrade); },
            [this](MDL1UpdatePtr update){ this->OnL1Update(update); })
        {

        }

        void OnNewOrder(OrderPtr order)
        {
            EncodeAndSendNewOrder(order);
        }

        void OnExecutedOrder(OrderPtr order)
        {
            EncodeAndSendOrderExecuted(order);
        }

        void OnCancelledOrder(OrderPtr order)
        {
            EncodeAndSendOrderCancelled(order);
            m_orders.erase(order->ClOrdId);
        }

        void OnRejectedOrder(OrderPtr order)
        {

        }

        void OnMDTrade(MDTradePtr mdTrade)
        {
            EncodeAndSendTrade(mdTrade);
        }

        void OnL1Update(MDL1UpdatePtr update)
        {

        }

        void OnTimeMultiplierChangeRequest(u_int64_t timeMultiplier) override
        {
            m_simulation.SetTimeMultiplier(timeMultiplier);
        }

        void OnNewOrderRequest(Order&& order) override
        {
            m_orders[order.ClOrdId] = order;
            m_simulation.OnNewOrder(&m_orders[order.ClOrdId]);
        }

        void OnCancelOrderRequest(const std::string& clOrderId) override
        {
            if (!m_orders.contains(clOrderId))
            {
                throw std::invalid_argument(std::format("Order {} does not exist", clOrderId));
            }

            m_simulation.OnCancelOrder(&m_orders[clOrderId]);
        }

        void Run()
        {
            Encoder::Run();
            m_simulation.Run();
        }

    private:
        RTSimulation<10000, std::chrono::milliseconds> m_simulation;
        std::unordered_map<std::string, Order> m_orders;
    };
}