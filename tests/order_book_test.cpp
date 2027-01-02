#include <gtest/gtest.h>

#include "orderbook/order_book.hpp"

using namespace ob;

// Starting book from our day 1-2 examples (prices in ticks of $0.0001)
class BookTest : public ::testing::Test {
protected:
    OrderBook book;
    const Trade dummy = {0, 0, 0, 0};
    void SetUp() override {
        book.add_limit({1001, 100, 100200, Side::Sell});  // S1
        book.add_limit({1002,  50, 100100, Side::Sell});  // S2
        book.add_limit({1003,  30, 100100, Side::Sell});  // S3
        book.add_limit({2001,  80, 100000, Side::Buy});   // B1
        book.add_limit({2002,  60,  99900, Side::Buy});   // B2
    }
};

/***            find            ***/

// a buy for 50 at $10.01 exactly fills S2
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

// a buy for 100 at $10.01 exactly fills S2 and S3 with the remaining 20 shares resting in the book at $10.01
TEST_F(BookTest, PartialFill) {
    auto trades = book.add_limit({9002, 100, 100100, Side::Buy});

    std::vector<Trade> expected = {{1002, 9002, 100100, 50}, {1003, 9002, 100100, 30}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    ASSERT_NE(book.find(9002), nullptr);
    EXPECT_EQ(book.find(9002)->shares, 20u);
    EXPECT_EQ(book.find(9002)->price, 100100u);
    EXPECT_EQ(book.find(9002)->side, Side::Buy);
    EXPECT_EQ(book.best_bid(), 100100u);
    EXPECT_EQ(book.best_ask(), 100200u);
}

// a buy for 40 at $10.00 has no match
TEST_F(BookTest, NoMatch) {
    auto trades = book.add_limit({9003, 40, 100000, Side::Buy});

    std::vector<Trade> expected = {};
    EXPECT_EQ(trades, expected);
    ASSERT_NE(book.find(9003), nullptr);
    EXPECT_EQ(book.find(9003)->shares, 40u);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// a buy for 200 at $10.02 fills S2, S3, and S1 with the remaining 20 shares resting in the book at $10.02
TEST_F(BookTest, BuySweep) {
    auto trades = book.add_limit({9004, 200, 100200, Side::Buy});

    std::vector<Trade> expected = {{1002, 9004, 100100, 50}, {1003, 9004, 100100, 30}, {1001, 9004, 100200, 100}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1001), nullptr);
    ASSERT_NE(book.find(9004), nullptr);
    EXPECT_EQ(book.find(9004)->shares, 20u);
    EXPECT_EQ(book.find(9004)->price, 100200u);
    EXPECT_EQ(book.find(9004)->side, Side::Buy);
    EXPECT_EQ(book.best_bid(), 100200u);
    EXPECT_FALSE(book.best_ask().has_value());
}

// a buy for 40 at $10.00 (which should rest behind B1), then a sell for 100 at $10.00, which fills B1 and partially fills the incoming buy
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
    EXPECT_EQ(book.find(9005), nullptr);
    ASSERT_NE(book.find(9003), nullptr);
    EXPECT_EQ(book.find(9003)->shares, 20u);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// a sell for 150 at $9.99 that fills B1 and B2 with 10 shares resting in the book at $9.99
TEST_F(BookTest, SellSweep) {
    auto trades = book.add_limit({9006, 150, 99900, Side::Sell});

    std::vector<Trade> expected = {{2001, 9006, 100000, 80u}, {2002, 9006, 99900, 60u}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2002), nullptr);
    ASSERT_NE(book.find(9006), nullptr);
    EXPECT_EQ(book.find(9006)->shares, 10u);
    EXPECT_EQ(book.find(9006)->price, 99900u);
    EXPECT_EQ(book.find(9006)->side, Side::Sell);
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_EQ(book.best_ask(), 99900u);
}

/***            cancel            ***/

// cancel S2, so S3 becomes the front of its level
TEST_F(BookTest, CancelFrontOfLevel) {
    EXPECT_TRUE(book.cancel(1002));
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.best_ask(), 100100u);
    EXPECT_EQ(book.best_bid(), 100000u);

    auto trades = book.add_limit({9007, 30, 100100, Side::Buy});
    std::vector<Trade> expected = {{1003, 9007, 100100, 30}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1003), nullptr);
    EXPECT_EQ(book.find(9007), nullptr);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100200u);
}

// a sell for 20 at $10.01 so that S3 is the middle of its level, so after canceling S3, a sweep of its level does not execute it
TEST_F(BookTest, CancelMiddle) {
    auto trades1 = book.add_limit({9009, 20, 100100, Side::Sell});
    std::vector<Trade> expected1 = {};
    EXPECT_EQ(trades1, expected1);
    ASSERT_NE(book.find(9009), nullptr);
    EXPECT_TRUE(book.cancel(1003));
    ASSERT_NE(book.find(9009), nullptr);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    
    auto trades2 = book.add_limit({9010, 70, 100100, Side::Buy});
    std::vector<Trade> expected2 = {{1002, 9010, 100100, 50}, {9009, 9010, 100100, 20}};
    EXPECT_EQ(trades2, expected2);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(9009), nullptr);
    EXPECT_EQ(book.find(9010), nullptr);
    EXPECT_EQ(book.best_ask(), 100200u);
    EXPECT_EQ(book.best_bid(), 100000u);
}

// cancel S1, which is the last at its level, so a buy for 200 at $10.02 fills S2 and S3 at $10.01, but nothing at $10.02
TEST_F(BookTest, CancelLastAtLevel) {
    EXPECT_TRUE(book.cancel(1001));
    EXPECT_EQ(book.find(1001), nullptr);

    auto trades = book.add_limit({9011, 200, 100200, Side::Buy});
    std::vector<Trade> expected = {{1002, 9011, 100100, 50}, {1003, 9011, 100100, 30}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    ASSERT_NE(book.find(9011), nullptr);
    EXPECT_EQ(book.find(9011)->shares, 120u);
    EXPECT_EQ(book.find(9011)->price, 100200u);
    EXPECT_EQ(book.find(9011)->side, Side::Buy);
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_EQ(book.best_bid(), 100200u);
}

// cancel B1, so best bid becomes $9.99
TEST_F(BookTest, CancelOnlyOrderOnBestLevel) {
    EXPECT_TRUE(book.cancel(2001));
    EXPECT_EQ(book.find(2001), nullptr);
    EXPECT_EQ(book.best_bid(), 99900u);
    EXPECT_EQ(book.best_ask(), 100100u);    
}

// cancel unknown order id returns false and book is unchanged
TEST_F(BookTest, CancelUnknownOrderId) {
    EXPECT_FALSE(book.cancel(9999));
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
    ASSERT_NE(book.find(1001), nullptr);
    EXPECT_EQ(book.find(1001)->shares, 100u);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 50u);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    ASSERT_NE(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2001)->shares, 80u);
    ASSERT_NE(book.find(2002), nullptr);
    EXPECT_EQ(book.find(2002)->shares, 60u);
}

/***            reduce            ***/

// reduce S2 by 20 so it has 30 remaining and remains top of its level
TEST_F(BookTest, ReducePartial) {
    EXPECT_TRUE(book.reduce(1002, 20));
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 30u);
    EXPECT_EQ(book.best_ask(), 100100u);

    auto trades = book.add_limit({9008, 20, 100100, Side::Buy});
    std::vector<Trade> expected = {{1002, 9008, 100100, 20}};
    EXPECT_EQ(trades, expected);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 10u);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    EXPECT_EQ(book.find(9008), nullptr);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// reduce S3 by 30 so it has 0 remaining and is removed from the book
TEST_F(BookTest, ReduceFull) {
    EXPECT_TRUE(book.reduce(1003, 30));
    EXPECT_EQ(book.find(1003), nullptr);
    EXPECT_EQ(book.best_ask(), 100100u);

    auto trades = book.add_limit({9009, 50, 100100, Side::Buy});
    std::vector<Trade> expected = {{1002, 9009, 100100, 50}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(9009), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    EXPECT_EQ(book.best_ask(), 100200u);
    EXPECT_EQ(book.best_bid(), 100000u);
}

// reduce S3 by 50, which is more than its remaining shares, so book remains unchanged
TEST_F(BookTest, ReducePastZero) {
    EXPECT_FALSE(book.reduce(1003, 50));
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// reduce on an id that isn't in the book returns false and changes nothing
TEST_F(BookTest, ReduceUnknownId) {
    EXPECT_FALSE(book.reduce(9999, 10));
    EXPECT_EQ(book.best_ask(), 100100u);
    EXPECT_EQ(book.best_bid(), 100000u);
    ASSERT_NE(book.find(1001), nullptr);
    EXPECT_EQ(book.find(1001)->shares, 100u);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 50u);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    ASSERT_NE(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2001)->shares, 80u);
    ASSERT_NE(book.find(2002), nullptr);
    EXPECT_EQ(book.find(2002)->shares, 60u);
}

/***            replace            ***/

// replace B1 with a new buy for 40 shares at $9.98, which should not cross existing asks
TEST_F(BookTest, ReplaceNonCrossing) {
    std::vector<Trade> out = {dummy};
    bool success = book.replace(2001, {3001, 40, 99800, Side::Buy}, out);
    EXPECT_EQ(out, std::vector<Trade>{});
    EXPECT_TRUE(success);
    EXPECT_EQ(book.find(2001), nullptr);
    ASSERT_NE(book.find(3001), nullptr);
    EXPECT_EQ(book.find(3001)->shares, 40u);
    EXPECT_EQ(book.find(3001)->price, 99800u);
    EXPECT_EQ(book.find(3001)->side, Side::Buy);
    EXPECT_EQ(book.best_bid(), 99900u);
    EXPECT_EQ(book.best_ask(), 100100u);
}

// replace S2, the top of the $10.01 level, with a new sell for the same shares and price, ensuring it does not remain top of its level
TEST_F(BookTest, ReplaceLosesPriority) {
    std::vector<Trade> out = {dummy};
    bool success = book.replace(1002, {3002, 50, 100100, Side::Sell}, out);
    EXPECT_EQ(out, std::vector<Trade>{});
    EXPECT_TRUE(success);
    EXPECT_EQ(book.find(1002), nullptr);
    ASSERT_NE(book.find(3002), nullptr);
    EXPECT_EQ(book.find(3002)->shares, 50u);
    EXPECT_EQ(book.find(3002)->price, 100100u);
    EXPECT_EQ(book.find(3002)->side, Side::Sell);

    auto trades = book.add_limit({3003, 80, 100100, Side::Buy});
    std::vector<Trade> expected = {{1003, 3003, 100100, 30}, {3002, 3003, 100100, 50}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.find(1003), nullptr);
    EXPECT_EQ(book.find(3002), nullptr);
    EXPECT_EQ(book.find(3003), nullptr);
    EXPECT_EQ(book.best_ask(), 100200u);
    EXPECT_EQ(book.best_bid(), 100000u);
}

// replace B1 with a new buy for 100 shares at $10.01, which should cross existing asks
TEST_F(BookTest, ReplaceCrossing) {
    std::vector<Trade> out = {dummy};
    bool success = book.replace(2001, {3003, 100, 100100, Side::Buy}, out);
    std::vector<Trade> expected = {{1002, 3003, 100100, 50}, {1003, 3003, 100100, 30}};
    EXPECT_EQ(out, expected);
    EXPECT_TRUE(success);
    EXPECT_EQ(book.find(2001), nullptr);
    ASSERT_NE(book.find(3003), nullptr);
    EXPECT_EQ(book.find(3003)->shares, 20u);
    EXPECT_EQ(book.find(3003)->price, 100100u);
    EXPECT_EQ(book.find(3003)->side, Side::Buy);
    EXPECT_EQ(book.best_ask(), 100200u);
    EXPECT_EQ(book.best_bid(), 100100u);
}

// replace unknown order id returns false
TEST_F(BookTest, ReplaceUnknownOrderId) {
    std::vector<Trade> out = {dummy};
    bool success = book.replace(9999, {3004, 100, 100100, Side::Buy}, out);
    EXPECT_FALSE(success);
    EXPECT_EQ(out, std::vector<Trade>{dummy});
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
    ASSERT_NE(book.find(1001), nullptr);
    EXPECT_EQ(book.find(1001)->shares, 100u);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 50u);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    ASSERT_NE(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2001)->shares, 80u);
    ASSERT_NE(book.find(2002), nullptr);
    EXPECT_EQ(book.find(2002)->shares, 60u);
}

// replace using an existing order id returns false
TEST_F(BookTest, ReplaceNewIdAlreadyExists) {
    std::vector<Trade> out = {dummy};
    bool success = book.replace(2001, {1002, 100, 100100, Side::Buy}, out);
    EXPECT_FALSE(success);
    EXPECT_EQ(out, std::vector<Trade>{dummy});
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
    ASSERT_NE(book.find(1001), nullptr);
    EXPECT_EQ(book.find(1001)->shares, 100u);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 50u);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    ASSERT_NE(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2001)->shares, 80u);
    ASSERT_NE(book.find(2002), nullptr);
    EXPECT_EQ(book.find(2002)->shares, 60u);
}

// replace an order with a different side, should default to existing side
TEST_F(BookTest, ReplaceDifferentSide) {
    std::vector<Trade> out = {dummy};
    bool success = book.replace(2001, {3004, 40, 99800, Side::Sell}, out);
    EXPECT_EQ(out, std::vector<Trade>{});
    EXPECT_TRUE(success);
    EXPECT_EQ(book.find(2001), nullptr);
    ASSERT_NE(book.find(3004), nullptr);
    EXPECT_EQ(book.find(3004)->shares, 40u);
    EXPECT_EQ(book.find(3004)->price, 99800u);
    EXPECT_EQ(book.find(3004)->side, Side::Buy);
    EXPECT_EQ(book.best_ask(), 100100u);
    EXPECT_EQ(book.best_bid(), 99900u);
}

// replace an order using the same id should return false
TEST_F(BookTest, ReplaceSameId) {
    std::vector<Trade> out = {dummy};
    bool success = book.replace(2001, {2001, 100, 100100, Side::Buy}, out);
    EXPECT_FALSE(success);
    EXPECT_EQ(out, std::vector<Trade>{dummy});
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
    ASSERT_NE(book.find(1001), nullptr);
    EXPECT_EQ(book.find(1001)->shares, 100u);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 50u);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    ASSERT_NE(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2001)->shares, 80u);
    ASSERT_NE(book.find(2002), nullptr);
    EXPECT_EQ(book.find(2002)->shares, 60u);
}
/***            add_resting            ***/
// a buy at $10.01 (which crosses best ask) should be added as a resting order, so both it and S2 exist in the book
TEST_F(BookTest, AddRestingBuyCrossingBestAsk) {
    auto success = book.add_resting({3001, 100, 100100, Side::Buy});
    EXPECT_TRUE(success);
    ASSERT_NE(book.find(3001), nullptr);
    EXPECT_EQ(book.find(3001)->shares, 100u);
    EXPECT_EQ(book.find(3001)->price, 100100u);
    EXPECT_EQ(book.find(3001)->side, Side::Buy);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 50u);
    EXPECT_EQ(book.find(1002)->price, 100100u);
    EXPECT_EQ(book.find(1002)->side, Side::Sell);
    EXPECT_EQ(book.best_ask(), 100100u);
    EXPECT_EQ(book.best_bid(), 100100u);
}

// a sell at $10.01 is behind S3 in the book
TEST_F(BookTest, AddToBackOfLevel) {
    auto success = book.add_resting({3002, 20, 100100, Side::Sell});
    EXPECT_TRUE(success);
    ASSERT_NE(book.find(3002), nullptr);
    EXPECT_EQ(book.find(3002)->shares, 20u);
    EXPECT_EQ(book.find(3002)->price, 100100u);
    EXPECT_EQ(book.find(3002)->side, Side::Sell);

    auto trades2 = book.add_limit({3003, 100, 100100, Side::Buy});
    std::vector<Trade> expected = {{1002, 3003, 100100, 50}, {1003, 3003, 100100, 30}, {3002, 3003, 100100, 20}};
    EXPECT_EQ(trades2, expected);
    EXPECT_EQ(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1003), nullptr);
    EXPECT_EQ(book.find(3002), nullptr);
    EXPECT_EQ(book.find(3003), nullptr);
    EXPECT_EQ(book.best_ask(), 100200u);
    EXPECT_EQ(book.best_bid(), 100000u);
}

// adding an order with a duplicate id should return false and not modify the book
TEST_F(BookTest, AddDuplicateId) {
    auto success = book.add_resting({1001, 100, 100100, Side::Buy});
    EXPECT_FALSE(success);
    EXPECT_EQ(book.best_bid(), 100000u);
    EXPECT_EQ(book.best_ask(), 100100u);
    ASSERT_NE(book.find(1001), nullptr);
    EXPECT_EQ(book.find(1001)->shares, 100u);
    EXPECT_EQ(book.find(1001)->price, 100200u);
    ASSERT_NE(book.find(1002), nullptr);
    EXPECT_EQ(book.find(1002)->shares, 50u);
    ASSERT_NE(book.find(1003), nullptr);
    EXPECT_EQ(book.find(1003)->shares, 30u);
    ASSERT_NE(book.find(2001), nullptr);
    EXPECT_EQ(book.find(2001)->shares, 80u);
    ASSERT_NE(book.find(2002), nullptr);
    EXPECT_EQ(book.find(2002)->shares, 60u);
}

// adding a new best bid that should not cross the best ask
TEST_F(BookTest, AddBestBidNotCrossingBestAsk) {
    auto success = book.add_resting({3004, 100, 100050, Side::Buy});
    EXPECT_TRUE(success);
    ASSERT_NE(book.find(3004), nullptr);
    EXPECT_EQ(book.find(3004)->shares, 100u);
    EXPECT_EQ(book.find(3004)->price, 100050u);
    EXPECT_EQ(book.find(3004)->side, Side::Buy);
    EXPECT_EQ(book.best_ask(), 100100u);
    EXPECT_EQ(book.best_bid(), 100050u);
}

// adding a new best ask that should not cross the best bid
TEST_F(BookTest, AddBestAskNotCrossingBestBid) {
    auto success = book.add_resting({3005, 100, 100050, Side::Sell});
    EXPECT_TRUE(success);
    ASSERT_NE(book.find(3005), nullptr);
    EXPECT_EQ(book.find(3005)->shares, 100u);
    EXPECT_EQ(book.find(3005)->price, 100050u);
    EXPECT_EQ(book.find(3005)->side, Side::Sell);
    EXPECT_EQ(book.best_ask(), 100050u);
    EXPECT_EQ(book.best_bid(), 100000u);
}