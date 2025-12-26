#include "../core/market_data_simulation_manager.hpp"
#include "finam/csv_trades_loader.hpp"
#include "request_processor.hpp"
//#include <iostream>

using namespace CRPT::Realtime;
using namespace CRPT::Core;

int main(int argc, char** argv)
{
    Finam::CSVTradesLoader tradesLoader({"/home/hexteran/Downloads/finam_trades//2025-07-04.csv"});
    MarketDataSimulationManager marketDataManager({MDRow(tradesLoader.GetTrades())});
    WsServer server;
    Gateway gateway(server, 9002);

    RequestProcessor requestProcessor(marketDataManager, gateway);
    server.set_new_message_callback([&requestProcessor](const std::string& message) {requestProcessor.Decode(message);});

    requestProcessor.Run();

    std::this_thread::sleep_for(std::chrono::seconds(1000000));
    return 0;
}