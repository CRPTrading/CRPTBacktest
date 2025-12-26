#pragma once

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <rapidjson/document.h>

#include "gateway.hpp"
#include "../core/entity.hpp"
namespace CRPT::Realtime
{
    using namespace CRPT::Core;
    class Decoder
    {
    public:
        Decoder()
        {
        }

        void Decode(const std::string& message)
        {
            try
            {
                rapidjson::Document doc;
                rapidjson::ParseResult ok = doc.Parse(message.c_str());

                if (!ok)
                    throw std::invalid_argument("Message can't be parsed: " + message);

                if (doc["type"] == "time_multiplier")
                {
                    u_int64_t value;
                    if (tryGetUInt64(doc, "value", value))
                        OnTimeMultiplierChangeRequest(value);
                }
                else if (doc["type"] == "new_order")
                {
                    Order order;
                    std::string side;
                    std::string type;
                    std::string instrument;

                    if (tryGetString(doc, "side", side) &&
                        tryGetString(doc, "order_type", type) &&
                        tryGetString(doc, "cl_order_id", order.ClOrdId) &&
                        tryGetString(doc, "instrument", instrument) &&
                        tryGetDouble(doc, "qty", order.Qty))
                    {
                        order.OrderSide = side == "buy" ? Side::Buy : Side::Sell;
                        order.Type = type == "limit" ? OrderType::Limit : OrderType::Market;
                        order.Instrument = instrument;

                        if (order.Type == OrderType::Limit)
                        {
                            if (!tryGetDouble(doc, "price", order.Price))
                            {
                                throw std::invalid_argument(std::format("Order clOrdId={} has type limit but doesn't contain price: {}", order.ClOrdId, message));
                            }
                        }

                        OnNewOrderRequest(std::move(order));
                    }
                    else
                    {
                        throw std::invalid_argument(std::format("new_order message doesn't contain all required fields: {}", message));
                    }
                }
                else if (doc["type"] == "cancel_order")
                {
                    std::string clOrderId;
                    if (!tryGetString(doc, "cl_order_id", clOrderId))
                    {
                        throw std::invalid_argument(std::format("cancel_order message doesn't contain all required fields: {}", message));
                    }

                    OnCancelOrderRequest(clOrderId);
                }
            }
            catch (std::invalid_argument &ex)
            {
                std::cerr << ex.what() << '\n';
            }
        }

        virtual void OnTimeMultiplierChangeRequest(u_int64_t timeMultiplier)
        {
        }

        virtual void OnNewOrderRequest(Order&& order)
        {
        }

        virtual void OnCancelOrderRequest(const std::string& clOrderId)
        {
        }

    private:
        bool tryGetDouble(rapidjson::Document& doc, std::string_view field, double& result)
        {
            if (doc.HasMember(field.data()) && doc[field.data()].IsDouble())
            {
                result = doc[field.data()].GetDouble();
                return true;
            }
            return false;
        }

        bool tryGetInt64(rapidjson::Document& doc, std::string_view field, int64_t& result)
        {
            if (doc.HasMember(field.data()) && doc[field.data()].IsInt64())
            {
                result = doc[field.data()].GetInt64();
                return true;
            }
            return false;
        }

        bool tryGetUInt64(rapidjson::Document& doc, std::string_view field, u_int64_t& result)
        {
            if (doc.HasMember(field.data()) && doc[field.data()].IsUint64())
            {
                result = doc[field.data()].GetUint64();
                return true;
            }
            return false;
        }

        bool tryGetString(rapidjson::Document& doc, std::string_view field, std::string& result)
        {
            if (doc.HasMember(field.data()))
            {
                result = doc[field.data()].GetString();
                return true;
            }
            return false;
        }
    };
}