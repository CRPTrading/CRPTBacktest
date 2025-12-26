#pragma once

#include "../../core/market_data_simulation_manager.hpp"

#include <ctime>
#include <cctype>
#include <filesystem>

namespace CRPT::Realtime::Finam
{
using namespace CRPT::Core;

class CSVTradesLoader : public IMarketDataTradesManager
{
public:
    CSVTradesLoader();
    CSVTradesLoader(CSVTradesLoader &&) = delete;
    CSVTradesLoader(CSVTradesLoader &) = delete;
    CSVTradesLoader(const CSVTradesLoader &) = delete;
    CSVTradesLoader(std::vector<std::string> paths)
    {
        for (auto &path : paths)
            _loadData(path);
        _sortData();
        for (auto& trade: _data)
        {
            _pointers.push_back(&trade);
        }
    }

    std::vector<MDTrade> &GetTrades()
    {
        return _data;
    }

private:
    void _loadData(const std::string &path)
    {
        auto rawLines = Helpers::ReadCSV(path);

        // Optional: infer instrument from filename (e.g. "SBER" from "SBER.csv")
        const std::string instrument = "SiH6_250428_251219";//std::filesystem::path(path).stem().string();

        for (auto &line : rawLines)
        {
            if (line.size() < 6)
                continue;


            if (line[0] == "DATE" || line[0] == "<DATE>")
                continue;

            const std::string &date = line[0];
            const std::string &time = line[1];

            if (date.size() != 8 || time.size() < 8)
                continue;

            int year = std::stoi(date.substr(0, 4));
            int month = std::stoi(date.substr(4, 2));
            int day = std::stoi(date.substr(6, 2));

            int hour = std::stoi(time.substr(0, 2));
            int min = std::stoi(time.substr(3, 2));
            int sec = std::stoi(time.substr(6, 2));

            std::tm tm{};
            tm.tm_year = year - 1900;
            tm.tm_mon = month - 1;
            tm.tm_mday = day;
            tm.tm_hour = hour;
            tm.tm_min = min;
            tm.tm_sec = sec;
            tm.tm_isdst = 0;

            std::time_t epochSeconds = 0;
#if defined(_WIN32)
            epochSeconds = _mkgmtime(&tm);
#else
            epochSeconds = timegm(&tm);
#endif

            if (epochSeconds == static_cast<std::time_t>(-1))
                continue;

            MDTrade update{};
            update.EventTimestamp = static_cast<long>(epochSeconds*1000);
            update.LocalTimestamp = static_cast<long>(epochSeconds*1000);
            update.Price = std::stod(line[2]);
            update.Qty = std::stod(line[3]);

            char oper = line[5].empty() ? '\0' : static_cast<char>(std::toupper(static_cast<unsigned char>(line[5][0])));
            update.AggressorSide = (oper == 'B') ? Side::Buy : Side::Sell;

            update.Instrument = instrument;

            _data.push_back(std::move(update));
        }
    }

    inline void _sortData()
    {
        // Quite time consuming, but this application is not latency-sensitive
        std::sort(_data.begin(), _data.end(), [](MDTrade &a, MDTrade &b)
                  { return a.EventTimestamp < b.EventTimestamp; });
    }

private:
    int _cursor{0};
    int _size{0};
};
}