#include <gtest/gtest.h>
#include "orderbook/order_book.hpp"

using namespace ob;

// Starting book from our day 1-2 examples (prices in ticks of $0.0001)
class BookTest : public ::testing::Test {
protected:
    OrderBook book;
    void SetUp() override {
        book.add_limit({1001, 100, 100200, Side::Sell});  // S1
        book.add_limit({1002,  50, 100100, Side::Sell});  // S2
        book.add_limit({1003,  30, 100100, Side::Sell});  // S3
        book.add_limit({2001,  80, 100000, Side::Buy});   // B1
        book.add_limit({2002,  60,  99900, Side::Buy});   // B2
    }
};

// Example A: a buy for 50 at $10.01 exactly fills S2
TEST_F(BookTest, ExactFillAtBestPrice) {
    auto trades = book.add_limit({9001, 50, 100100, Side::Buy});

    std::vector<Trade> expected = {{1002, 9001, 100100, 50}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(9001), nullptr);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// Example B: a buy for 100 at $10.01 exactly fills S2 and S3 with the remaining 20 shares resting in the book at $10.01
TEST_F(BookTest, PartialFill) {
    auto trades = book.add_limit({9002, 100, 100100, Side::Buy});

    std::vector<Trade> expected = {{1002, 9002, 100100, 50}, {1003, 9002, 100100, 30}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    ASSERT_NE(book.find(9002), nullptr);
    EXPECT_EQ(book.find(9002)->shares, 20u);
    EXPECT_EQ(book.best_bid(), 100100u);
    EXPECT_EQ(book.best_ask(), 100200u);
}

// Example C: a buy for 40 at $10.00 has no match
TEST_F(BookTest, NoMatch) {
    auto trades = book.add_limit({9003, 40, 100000, Side::Buy});

    std::vector<Trade> expected = {};
    EXPECT_EQ(trades, expected);
    ASSERT_NE(book.find(9003), nullptr);
    EXPECT_EQ(book.find(9003)->shares, 40u);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// Example D: a buy for 200 at $10.02 fills S2, S3, and S1 with the remaining 20 shares resting in the book at $10.02
TEST_F(BookTest, BuySweep) {
    auto trades = book.add_limit({9004, 200, 100200, Side::Buy});

    std::vector<Trade> expected = {{1002, 9004, 100100, 50}, {1003, 9004, 100100, 30}, {1001, 9004, 100200, 100}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1001), nullptr);
    ASSERT_NE(book.find(9004), nullptr);
    EXPECT_EQ(book.find(9004)->shares, 20u);
    EXPECT_EQ(book.best_bid(), 100200u);
    EXPECT_FALSE(book.best_ask().has_value());
}

// Example E: a buy for 40 at $10.00 (which should rest behind B1), then a sell for 100 at $10.00, which fills B1 and partially fills the incoming buy
TEST_F(BookTest, TimePriority) {
    auto trades1 = book.add_limit({9003, 40, 100000, Side::Buy});

    std::vector<Trade> expected1 = {};
    EXPECT_EQ(trades1, expected1);
    ASSERT_NE(book.find(9003), nullptr);
    EXPECT_EQ(book.find(9003)->shares, 40u);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);

    auto trades2 = book.add_limit({9005, 100, 100000, Side::Sell});

    std::vector<Trade> expected2 = {{2001, 9005, 100000, 80u}, {9003, 9005, 100000, 20u}};
    EXPECT_EQ(trades2, expected2);
    EXPECT_EQ(book.find(2001), nullptr);
    ASSERT_NE(book.find(9003), nullptr);
    EXPECT_EQ(book.find(9003)->shares, 20u);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// Example F: a sell for 150 at $9.99 that fills B1 and B2 with 10 shares resting in the book at $9.99
TEST_F(BookTest, SellSweep) {
    auto trades = book.add_limit({9006, 150, 99900, Side::Sell});

    std::vector<Trade> expected = {{2001, 9006, 100000, 80u}, {2002, 9006, 99900, 60u}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2002), nullptr);
    ASSERT_NE(book.find(9006), nullptr);
    EXPECT_EQ(book.find(9006)->shares, 10u);
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_EQ(book.best_ask(), 99900u);
}
