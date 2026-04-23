#include <gtest/gtest.h>
#include "order_book.h"

class OrderBookTest : public ::testing::Test {
protected:
    OrderBook book;
};

// Test: Add single BUY order
TEST_F(OrderBookTest, AddSingleBuyOrder) {
    Order buy{1, "ROSE", OrderSide::BUY, 100, 500};
    book.add_order(buy);
    
    EXPECT_EQ(book.get_best_bid_price(), 500);
    EXPECT_EQ(book.get_best_bid_quantity(), 100);
}

// Test: Add single SELL order
TEST_F(OrderBookTest, AddSingleSellOrder) {
    Order sell{1, "ROSE", OrderSide::SELL, 100, 500};
    book.add_order(sell);
    
    EXPECT_EQ(book.get_best_ask_price(), 500);
    EXPECT_EQ(book.get_best_ask_quantity(), 100);
}

// Test: Multiple orders at same price maintain FIFO
TEST_F(OrderBookTest, FIFOOrderAtSamePrice) {
    Order buy1{1, "ROSE", OrderSide::BUY, 50, 500};
    Order buy2{2, "ROSE", OrderSide::BUY, 100, 500};
    Order buy3{3, "ROSE", OrderSide::BUY, 75, 500};
    
    book.add_order(buy1);
    book.add_order(buy2);
    book.add_order(buy3);
    
    // All at same price level
    EXPECT_EQ(book.get_best_bid_price(), 500);
    EXPECT_EQ(book.get_best_bid_quantity(), 225);  // 50 + 100 + 75
    
    // Verify they're stored in deque (for FIFO access)
    const auto& bids = book.get_bids();
    EXPECT_EQ(bids.size(), 1);  // One price level
    EXPECT_EQ(bids.at(500).size(), 3);  // Three orders at this level
    
    // Verify order in deque (first one should be oldest)
    EXPECT_EQ(bids.at(500)[0].order_id, 1);
    EXPECT_EQ(bids.at(500)[1].order_id, 2);
    EXPECT_EQ(bids.at(500)[2].order_id, 3);
}

// Test: Bid prices sorted in descending order
TEST_F(OrderBookTest, BidPricesSortedDescending) {
    Order buy1{1, "ROSE", OrderSide::BUY, 100, 400};
    Order buy2{2, "ROSE", OrderSide::BUY, 100, 600};
    Order buy3{3, "ROSE", OrderSide::BUY, 100, 500};
    
    book.add_order(buy1);
    book.add_order(buy2);
    book.add_order(buy3);
    
    // Best bid should be highest price
    EXPECT_EQ(book.get_best_bid_price(), 600);
    
    const auto& bids = book.get_bids();
    auto it = bids.rbegin();
    EXPECT_EQ(it->first, 600);
    ++it;
    EXPECT_EQ(it->first, 500);
    ++it;
    EXPECT_EQ(it->first, 400);
}

// Test: Ask prices sorted in ascending order
TEST_F(OrderBookTest, AskPricesSortedAscending) {
    Order sell1{1, "ROSE", OrderSide::SELL, 100, 600};
    Order sell2{2, "ROSE", OrderSide::SELL, 100, 400};
    Order sell3{3, "ROSE", OrderSide::SELL, 100, 500};
    
    book.add_order(sell1);
    book.add_order(sell2);
    book.add_order(sell3);
    
    // Best ask should be lowest price
    EXPECT_EQ(book.get_best_ask_price(), 400);
    
    const auto& asks = book.get_asks();
    auto it = asks.begin();
    EXPECT_EQ(it->first, 400);
    ++it;
    EXPECT_EQ(it->first, 500);
    ++it;
    EXPECT_EQ(it->first, 600);
}

// Test: Remove quantity from price level
TEST_F(OrderBookTest, RemoveQuantityFromLevel) {
    Order buy1{1, "ROSE", OrderSide::BUY, 50, 500};
    Order buy2{2, "ROSE", OrderSide::BUY, 100, 500};
    Order buy3{3, "ROSE", OrderSide::BUY, 75, 500};
    
    book.add_order(buy1);
    book.add_order(buy2);
    book.add_order(buy3);
    
    // Remove 80 quantity (should take 50 from first, 30 from second)
    uint32_t removed = book.remove_quantity(OrderSide::BUY, 500, 80);
    EXPECT_EQ(removed, 80);
    
    // Remaining: 70 + 75 = 145
    EXPECT_EQ(book.get_best_bid_quantity(), 145);
    
    // Check FIFO: first order gone, second reduced, third unchanged
    const auto& bids = book.get_bids();
    EXPECT_EQ(bids.at(500).size(), 2);
    EXPECT_EQ(bids.at(500)[0].order_id, 2);
    EXPECT_EQ(bids.at(500)[0].quantity, 70);
    EXPECT_EQ(bids.at(500)[1].order_id, 3);
    EXPECT_EQ(bids.at(500)[1].quantity, 75);
}

// Test: Remove quantity that doesn't exist
TEST_F(OrderBookTest, RemoveFromNonexistentPrice) {
    Order buy{1, "ROSE", OrderSide::BUY, 100, 500};
    book.add_order(buy);
    
    uint32_t removed = book.remove_quantity(OrderSide::BUY, 600, 50);
    EXPECT_EQ(removed, 0);
    
    // Original bid unchanged
    EXPECT_EQ(book.get_best_bid_price(), 500);
    EXPECT_EQ(book.get_best_bid_quantity(), 100);
}

// Test: Empty order book
TEST_F(OrderBookTest, EmptyOrderBook) {
    EXPECT_EQ(book.get_best_bid_price(), 0);
    EXPECT_EQ(book.get_best_ask_price(), 0);
    EXPECT_EQ(book.get_best_bid_quantity(), 0);
    EXPECT_EQ(book.get_best_ask_quantity(), 0);
    EXPECT_EQ(book.get_bid_depth(), 0);
    EXPECT_EQ(book.get_ask_depth(), 0);
}

// Test: Remove entire price level
TEST_F(OrderBookTest, RemoveEntirePriceLevel) {
    Order buy1{1, "ROSE", OrderSide::BUY, 100, 500};
    Order buy2{2, "ROSE", OrderSide::BUY, 100, 600};
    
    book.add_order(buy1);
    book.add_order(buy2);
    
    // Remove entire level 500
    uint32_t removed = book.remove_quantity(OrderSide::BUY, 500, 100);
    EXPECT_EQ(removed, 100);
    
    // Price level should be gone
    EXPECT_EQ(book.get_best_bid_price(), 600);
    EXPECT_EQ(book.get_bid_depth(), 1);
}

// Test: Clear all orders
TEST_F(OrderBookTest, ClearAllOrders) {
    Order buy{1, "ROSE", OrderSide::BUY, 100, 500};
    Order sell{2, "ROSE", OrderSide::SELL, 100, 600};
    
    book.add_order(buy);
    book.add_order(sell);
    
    EXPECT_EQ(book.get_bid_depth(), 1);
    EXPECT_EQ(book.get_ask_depth(), 1);
    
    book.clear();
    
    EXPECT_EQ(book.get_bid_depth(), 0);
    EXPECT_EQ(book.get_ask_depth(), 0);
    EXPECT_EQ(book.get_best_bid_price(), 0);
    EXPECT_EQ(book.get_best_ask_price(), 0);
}
