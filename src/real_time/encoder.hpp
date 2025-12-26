#pragma once

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "gateway.hpp"
#include "../core/entity.hpp"
namespace CRPT::Realtime
{
    using namespace CRPT::Core;
    class Encoder
    {
    public:
        Encoder(Gateway& gateway) : m_gateway(gateway)
        {
        }

        void EncodeAndSendNewOrder(OrderPtr order)
        {
            std::string message;
            rapidjson::StringBuffer sb;
            rapidjson::Writer<rapidjson::StringBuffer> w(sb);

            const std::string typeStr = CRPT::Core::ToString(order->Type);
            const std::string sideStr = CRPT::Core::ToString(order->OrderSide);

            w.StartObject();

            w.Key("type");
            w.String("NewOrder", 8);

            w.Key("cl_order_id");
            w.String(order->ClOrdId.c_str(), order->ClOrdId.size());

            w.Key("create_timestamp");
            w.Int64(static_cast<std::int64_t>(order->CreateTimestamp));

            w.Key("order_type");
            w.String(typeStr.c_str(), typeStr.size());

            w.Key("side");
            w.String(sideStr.c_str(), sideStr.size());

            w.Key("price");
            w.Double(order->Price);

            w.Key("qty");
            w.Double(order->Qty);

            w.Key("instrument");
            w.String(order->Instrument.c_str(), order->Instrument.size());

            w.EndObject();
            
            m_gateway.SendMessage(std::string(sb.GetString(), sb.GetSize()));
        }

        void EncodeAndSendOrderExecuted(OrderPtr order)
        {
            std::string message;
            rapidjson::StringBuffer sb;
            rapidjson::Writer<rapidjson::StringBuffer> w(sb);

            const std::string typeStr = CRPT::Core::ToString(order->Type);
            const std::string sideStr = CRPT::Core::ToString(order->OrderSide);

            w.StartObject();

            w.Key("type");
            w.String("OrderExecuted", 13);

            w.Key("cl_order_id");
            w.String(order->ClOrdId.c_str(), order->ClOrdId.size());

            w.Key("last_report_timestamp");
            w.Int64(static_cast<std::int64_t>(order->LastReportTimestamp));

            w.Key("last_exec_price");
            w.Double(order->LastExecPrice);

            w.Key("filled_qty");
            w.Double(order->FilledQty);

            w.Key("side");
            w.String(sideStr.c_str(), sideStr.size());

            w.EndObject();
            
            m_gateway.SendMessage(std::string(sb.GetString(), sb.GetSize()));
        }

        void EncodeAndSendOrderCancelled(OrderPtr order)
        {
            std::string message;
            rapidjson::StringBuffer sb;
            rapidjson::Writer<rapidjson::StringBuffer> w(sb);

            const std::string typeStr = CRPT::Core::ToString(order->Type);
            const std::string sideStr = CRPT::Core::ToString(order->OrderSide);

            w.StartObject();

            w.Key("type");
            w.String("CancelOrder", 11);

            w.Key("cl_order_id");
            w.String(order->ClOrdId.c_str(), order->ClOrdId.size());

            w.Key("last_report_timestamp");
            w.Int64(static_cast<std::int64_t>(order->LastReportTimestamp));

            w.EndObject();
            
            m_gateway.SendMessage(std::string(sb.GetString(), sb.GetSize()));
        }

        void EncodeAndSendTrade(MDTradePtr mdTrade)
        {
            std::string message;
            rapidjson::StringBuffer sb;
            rapidjson::Writer<rapidjson::StringBuffer> w(sb);

            const std::string typeStr = CRPT::Core::ToString(mdTrade->Type);
            const std::string sideStr = CRPT::Core::ToString(mdTrade->AggressorSide);

            w.StartObject();

            w.Key("id");
            w.Uint64(static_cast<std::uint64_t>(mdTrade->Id));

            w.Key("event_timestamp");
            w.Int64(static_cast<std::int64_t>(mdTrade->EventTimestamp));

            w.Key("type");
            w.String(typeStr.c_str(), static_cast<rapidjson::SizeType>(typeStr.size()));

            w.Key("price");
            w.Double(mdTrade->Price);

            w.Key("qty");
            w.Double(mdTrade->Qty);

            w.Key("local_timestamp");
            w.Int64(static_cast<std::int64_t>(mdTrade->LocalTimestamp));

            w.Key("aggressor_side");
            w.String(sideStr.c_str(), static_cast<rapidjson::SizeType>(sideStr.size()));

            w.Key("instrument");
            w.String(mdTrade->Instrument.c_str(), mdTrade->Instrument.size());

            w.EndObject();
            
            m_gateway.SendMessage(std::string(sb.GetString(), sb.GetSize()));
        }

        void Run()
        {
            m_gateway.Run();
        }
    private:
        Gateway &m_gateway;
    };
}