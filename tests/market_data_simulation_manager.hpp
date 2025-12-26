#pragma once

#include <gtest/gtest.h>

#include "../src/core/market_data_simulation_manager.hpp"

using namespace CRPT::Core;
using namespace CRPT::Utils;

using BufferPtr = char*;


static std::vector<MDCustomUpdate> MakeCustomRow(size_t n, long start, long step)
{
    std::vector<MDCustomUpdate> v(n);
    for (size_t i = 0; i < n; ++i)
        v[i].EventTimestamp = start + static_cast<long>(i) * step;
    return v;
}

static std::vector<MDTrade> MakeTradeRow(size_t n, long start, long step, double price = 0.0)
{
    std::vector<MDTrade> v(n);
    for (size_t i = 0; i < n; ++i)
    {
        v[i].EventTimestamp = start + static_cast<long>(i) * step;
        v[i].Price = price;
    }
    return v;
}

TEST(MarketDataSimulationManager_StepNext, NextDoesNotAdvance)
{
    // Rows interleave to produce timestamps 0..14
    auto updates1 = MakeCustomRow(5, 0, 3); // 0,3,6,9,12
    auto updates2 = MakeCustomRow(5, 1, 3); // 1,4,7,10,13
    auto updates3 = MakeTradeRow (5, 2, 3, 2.0); // 2,5,8,11,14

    MarketDataSimulationManager manager(std::vector<MDRow>{updates1, updates2, updates3});

    auto p0a = manager.Next();
    ASSERT_NE(p0a, nullptr);
    EXPECT_EQ(p0a->EventTimestamp, 0);

    // Next() again should return the same item (no advance)
    auto p0b = manager.Next();
    ASSERT_NE(p0b, nullptr);
    EXPECT_EQ(p0b->EventTimestamp, 0);

    // Step() should now consume that same item
    auto s0 = manager.Step();
    ASSERT_NE(s0, nullptr);
    EXPECT_EQ(s0->EventTimestamp, 0);

    // After stepping once, Next should now show 1
    auto p1 = manager.Next();
    ASSERT_NE(p1, nullptr);
    EXPECT_EQ(p1->EventTimestamp, 1);

    // Step consumes 1, next becomes 2, etc.
    auto s1 = manager.Step();
    ASSERT_NE(s1, nullptr);
    EXPECT_EQ(s1->EventTimestamp, 1);

    auto p2 = manager.Next();
    ASSERT_NE(p2, nullptr);
    EXPECT_EQ(p2->EventTimestamp, 2);
}

TEST(MarketDataSimulationManager_StepNext, StepReturnsAllInOrderThenNull)
{
    auto updates1 = MakeCustomRow(5, 0, 3);
    auto updates2 = MakeCustomRow(5, 1, 3);
    auto updates3 = MakeTradeRow (5, 2, 3, 2.0);

    MarketDataSimulationManager manager(std::vector<MDRow>{updates1, updates2, updates3});

    int counter = 0;
    for (auto p = manager.Step(); p != nullptr; p = manager.Step())
    {
        EXPECT_EQ(p->EventTimestamp, counter);
        ++counter;
    }

    EXPECT_EQ(counter, 15); // 3 rows * 5 elements

    // Once exhausted, both Step and Next should be nullptr
    EXPECT_EQ(manager.Step(), nullptr);
    EXPECT_EQ(manager.Next(), nullptr);
}

TEST(MarketDataSimulationManager_StepNext, NextEventuallyBecomesNullAfterSteppingAll)
{
    auto updates1 = MakeCustomRow(2, 0, 2); // 0,2
    auto updates2 = MakeCustomRow(2, 1, 2); // 1,3

    MarketDataSimulationManager manager(std::vector<MDRow>{updates1, updates2});

    ASSERT_NE(manager.Next(), nullptr);

    // Consume all 4
    EXPECT_NE(manager.Step(), nullptr); // 0
    EXPECT_NE(manager.Step(), nullptr); // 1
    EXPECT_NE(manager.Step(), nullptr); // 2
    EXPECT_NE(manager.Step(), nullptr); // 3

    EXPECT_EQ(manager.Next(), nullptr);
    EXPECT_EQ(manager.Step(), nullptr);
}

TEST(MarketDataSimulationManager_StepNext, HandlesEmptyRows)
{
    std::vector<MDCustomUpdate> empty;

    auto updatesA = MakeCustomRow(3, 0, 2); // 0,2,4
    auto updatesB = MakeCustomRow(2, 1, 2); // 1,3

    MarketDataSimulationManager manager(std::vector<MDRow>{empty, updatesA, updatesB});

    std::vector<long> got;
    for (auto p = manager.Step(); p != nullptr; p = manager.Step())
        got.push_back(p->EventTimestamp);

    std::vector<long> expected{0,1,2,3,4};
    EXPECT_EQ(got, expected);
}

TEST(MarketDataSimulationManager_StepNext, NextReturnsMinimumTimestampAcrossRows)
{
    auto row1 = MakeCustomRow(3, 10, 10); // 10,20,30
    auto row2 = MakeCustomRow(3,  5, 10); //  5,15,25

    MarketDataSimulationManager manager(std::vector<MDRow>{row1, row2});

    auto p = manager.Next();
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(p->EventTimestamp, 5);

    // Next shouldn't advance
    auto p2 = manager.Next();
    ASSERT_NE(p2, nullptr);
    EXPECT_EQ(p2->EventTimestamp, 5);

    // Step consumes it; next becomes 10
    auto s = manager.Step();
    ASSERT_NE(s, nullptr);
    EXPECT_EQ(s->EventTimestamp, 5);

    auto p3 = manager.Next();
    ASSERT_NE(p3, nullptr);
    EXPECT_EQ(p3->EventTimestamp, 10);
}

TEST(MarketDataSimulationManager_StepNext, TieBreakIsDeterministic_ChoosesLastRowOnEqualTimestamp)
{
    // Your iterator/operator++ uses <= which means if timestamps tie,
    // the later row index wins. This test locks that behavior in.
    // If you WANT a different rule, change this expected behavior.

    auto rowA = MakeCustomRow(1, 0, 1);          // ts=0
    auto rowB = MakeTradeRow (1, 0, 1, 123.45);  // ts=0, different row, should win tie

    MarketDataSimulationManager manager(std::vector<MDRow>{rowA, rowB});

    auto p = manager.Next();
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(p->EventTimestamp, 0);

    EXPECT_EQ(reinterpret_cast<const void*>(p),
              reinterpret_cast<const void*>(rowB.data()));

    auto s = manager.Step();
    ASSERT_NE(s, nullptr);
    EXPECT_EQ(reinterpret_cast<const void*>(s),
              reinterpret_cast<const void*>(rowB.data()));
    s = manager.Step();
    EXPECT_EQ(manager.Next(), nullptr);
}

TEST(MarketDataSimulationManager_StepNext, StepAndNextStayConsistentDuringProgress)
{
    auto a = MakeCustomRow(3, 0, 3); // 0,3,6
    auto b = MakeCustomRow(3, 1, 3); // 1,4,7
    auto c = MakeCustomRow(3, 2, 3); // 2,5,8

    MarketDataSimulationManager manager(std::vector<MDRow>{a,b,c});

    // At each step: Next() should equal the upcoming Step()
    for (int expected = 0; expected < 9; ++expected)
    {
        auto p = manager.Next();
        ASSERT_NE(p, nullptr);
        EXPECT_EQ(p->EventTimestamp, expected);

        auto s = manager.Step();
        ASSERT_NE(s, nullptr);
        EXPECT_EQ(s->EventTimestamp, expected);
    }

    EXPECT_EQ(manager.Next(), nullptr);
    EXPECT_EQ(manager.Step(), nullptr);
}

TEST(MDRow, AllOperations)
{
    std::vector<MDCustomUpdate> updates1(5, MDCustomUpdate());
    for (size_t i = 0; i < updates1.size(); ++i)
    {
        updates1[i].EventTimestamp = i*2 + 1;
        updates1[i].Payload = i;
    }

    MDRow row1(updates1);
    for(size_t i = 0; i < row1.size(); ++i)
    {
        auto r = row1[i];
        EXPECT_EQ(r->EventTimestamp, i*2 + 1);
        EXPECT_EQ(r->Type, MarketDataType::Custom);
        EXPECT_EQ(MDCustomUpdatePtr(r)->Payload, double(i));
    }
}

TEST(MarketDataSimulationManagerTests, StepReturnsCorrectValue)
{
    std::vector<MDCustomUpdate> updates1(5, MDCustomUpdate());
    std::vector<MDCustomUpdate> updates2(5, MDCustomUpdate());
    std::vector<MDTrade> updates3(5, MDTrade());
    for (size_t i = 0; i < updates1.size(); ++i)
        updates1[i].EventTimestamp = i*3;
    for (size_t i = 0; i < updates2.size(); ++i)
        updates2[i].EventTimestamp = i*3 + 1;
    for (size_t i = 0; i < updates3.size(); ++i)
    {
        updates3[i].EventTimestamp = i*3 + 2;
        updates3[i].Price = 2;
    }
    MarketDataSimulationManager manager(std::vector<MDRow>{updates1, updates2, updates3});
    auto counter = 0;
    for(auto p = manager.Step(); p != nullptr; p = manager.Step())
    {
        EXPECT_EQ(p->EventTimestamp, counter);
        if(counter == 5)
        {
            auto p_next = manager.Next();
            EXPECT_EQ(p_next->EventTimestamp, counter + 1);
        }
        if (p->Type == MarketDataType::Trade)
        {
            EXPECT_DOUBLE_EQ(MDTradePtr(p)->Price, 2.);
        }
        ++counter;
    }
    EXPECT_EQ(counter, 15);
}