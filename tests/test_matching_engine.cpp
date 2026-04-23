#include <gtest/gtest.h>
#include "matching_engine.h"

class MatchingEngineTest : public ::testing::Test {
protected:
    MatchingEngine engine;
};

// Test: Buy market order matches against single sell order (full fill)
TEST_F(MatchingEngineTest, BuyMarketOrderFullFill) {
    // First, add a seller - no match, order sits in book
    Order sell{1, "ROSE", OrderSide::SELL, 100, 500};
    auto reports1 = engine.process_order(sell);
    
    // Seller sits in book, no reports generated
    EXPECT_EQ(reports1.size(), 0);
    
    // Now market buy matches it
    Order buy{2, "ROSE", OrderSide::BUY, 100, 600};
    auto reports2 = engine.process_order(buy);
    
    // Should get execution report for buyer
    EXPECT_EQ(reports2.size(), 1);
    EXPECT_EQ(reports2[0].order_id, 2);
    EXPECT_EQ(reports2[0].side, OrderSide::BUY);
    EXPECT_EQ(reports2[0].filled_quantity, 100);
    EXPECT_EQ(reports2[0].filled_price, 500);
    EXPECT_EQ(reports2[0].exec_status, ExecutionStatus::FILLED);
}

// Test: Sell market order matches against buy order
TEST_F(MatchingEngineTest, SellMarketOrderFullFill) {
    // First, add a buyer - no match, order sits in book
    Order buy{1, "ROSE", OrderSide::BUY, 100, 500};
    auto reports1 = engine.process_order(buy);
    
    // Buyer sits in book, no reports generated
    EXPECT_EQ(reports1.size(), 0);
    
    // Now market sell matches it
    Order sell{2, "ROSE", OrderSide::SELL, 100, 400};
    auto reports2 = engine.process_order(sell);
    
    // Should get execution report for seller
    EXPECT_EQ(reports2.size(), 1);
    EXPECT_EQ(reports2[0].order_id, 2);
    EXPECT_EQ(reports2[0].side, OrderSide::SELL);
    EXPECT_EQ(reports2[0].filled_quantity, 100);
    EXPECT_EQ(reports2[0].filled_price, 500);
    EXPECT_EQ(reports2[0].exec_status, ExecutionStatus::FILLED);
}

// Test: Partial fill scenario
TEST_F(MatchingEngineTest, PartialFill) {
    // Seller posts 60 at 500
    Order sell1{1, "ROSE", OrderSide::SELL, 60, 500};
    engine.process_order(sell1);
    
    // Seller posts 40 at 600
    Order sell2{2, "ROSE", OrderSide::SELL, 40, 600};
    engine.process_order(sell2);
    
    // Buyer wants 100 at market
    Order buy{3, "ROSE", OrderSide::BUY, 100, 999};
    auto reports = engine.process_order(buy);
    
    // Should match both sellers (60 + 40 = 100) and generate one report
    EXPECT_GE(reports.size(), 1);
    EXPECT_EQ(reports[0].order_id, 3);
    EXPECT_EQ(reports[0].filled_quantity, 100);
    EXPECT_EQ(reports[0].exec_status, ExecutionStatus::FILLED);
}

// Test: No liquidity - orders sit in book
TEST_F(MatchingEngineTest, NoLiquidity) {
    // Buyer wants 100 but no sellers - order sits in book, no report
    Order buy{1, "ROSE", OrderSide::BUY, 100, 500};
    auto reports = engine.process_order(buy);
    
    // No report generated - order just sits in book
    EXPECT_EQ(reports.size(), 0);
    
    // Order should be in book for future matching
    OrderBook& book = engine.get_order_book("ROSE");
    EXPECT_EQ(book.get_best_bid_price(), 500);
}

// Test: FIFO matching at same price level
TEST_F(MatchingEngineTest, FIFOMatchingAtSamePrice) {
    // Two sellers at same price
    Order sell1{1, "ROSE", OrderSide::SELL, 50, 500};
    Order sell2{2, "ROSE", OrderSide::SELL, 60, 500};
    
    engine.process_order(sell1);
    engine.process_order(sell2);
    
    // Buyer wants 80 - should take from sell1 (old) first, then partial from sell2
    Order buy{3, "ROSE", OrderSide::BUY, 80, 600};
    auto reports = engine.process_order(buy);
    
    EXPECT_EQ(reports.size(), 1);
    EXPECT_EQ(reports[0].filled_quantity, 80);
    // Should fill oldest order first (sell1's 50, then 30 of sell2's 60)
    
    // Verify order book: should have 30 left from sell2
    OrderBook& book = engine.get_order_book("ROSE");
    EXPECT_EQ(book.get_best_ask_price(), 500);
    EXPECT_EQ(book.get_best_ask_quantity(), 30);
}

// Test: Multiple instruments isolated
TEST_F(MatchingEngineTest, MultipleInstrumentsIsolated) {
    // Add sellers for two different instruments
    Order sell1{1, "ROSE", OrderSide::SELL, 100, 500};
    Order sell2{2, "TULIP", OrderSide::SELL, 100, 300};
    
    engine.process_order(sell1);
    engine.process_order(sell2);
    
    // Buy ROSE - should only match ROSE seller
    Order buy{3, "ROSE", OrderSide::BUY, 100, 600};
    auto reports = engine.process_order(buy);
    
    EXPECT_EQ(reports.size(), 1);
    EXPECT_EQ(reports[0].filled_quantity, 100);
    
    // TULIP should still be unmatched
    OrderBook& tulip_book = engine.get_order_book("TULIP");
    EXPECT_EQ(tulip_book.get_best_ask_price(), 300);
}

// Test: Multiple price levels
TEST_F(MatchingEngineTest, MultiplePriceLevels) {
    // Sellers at multiple prices
    Order sell1{1, "ROSE", OrderSide::SELL, 50, 400};
    Order sell2{2, "ROSE", OrderSide::SELL, 60, 500};
    Order sell3{3, "ROSE", OrderSide::SELL, 40, 600};
    
    engine.process_order(sell1);
    engine.process_order(sell2);
    engine.process_order(sell3);
    
    // Buyer wants 120 - should match from lowest price upwards
    Order buy{4, "ROSE", OrderSide::BUY, 120, 700};
    auto reports = engine.process_order(buy);
    
    EXPECT_EQ(reports.size(), 1);
    EXPECT_EQ(reports[0].filled_quantity, 120);
    EXPECT_EQ(reports[0].exec_status, ExecutionStatus::FILLED);
    
    // Should have matched sell1 (50) + sell2 (60) + 10 of sell3 (40)
    OrderBook& book = engine.get_order_book("ROSE");
    EXPECT_EQ(book.get_best_ask_price(), 600);
    EXPECT_EQ(book.get_best_ask_quantity(), 30);  // 40 - 10
}

// Test: Order less liquidity than needed - partial fill then sits in book
TEST_F(MatchingEngineTest, InsufficientLiquidity) {
    // Only 50 available
    Order sell{1, "ROSE", OrderSide::SELL, 50, 500};
    engine.process_order(sell);
    
    // Buyer wants 100
    Order buy{2, "ROSE", OrderSide::BUY, 100, 600};
    auto reports = engine.process_order(buy);
    
    // Should get one report for partial fill of 50
    EXPECT_EQ(reports.size(), 1);
    
    // Report should be partial fill
    EXPECT_EQ(reports[0].exec_status, ExecutionStatus::PARTIALLY_FILLED);
    EXPECT_EQ(reports[0].filled_quantity, 50);
    
    // Remaining buy order should be in book
    OrderBook& book = engine.get_order_book("ROSE");
    EXPECT_EQ(book.get_best_bid_price(), 600);
}

// Test: Clear engine
TEST_F(MatchingEngineTest, ClearEngine) {
    Order buy{1, "ROSE", OrderSide::BUY, 100, 500};
    Order sell{2, "TULIP", OrderSide::SELL, 100, 300};
    
    engine.process_order(buy);
    engine.process_order(sell);
    
    engine.clear();
    
    // Both books should be empty
    EXPECT_EQ(engine.get_order_book("ROSE").get_best_bid_price(), 0);
    EXPECT_EQ(engine.get_order_book("TULIP").get_best_ask_price(), 0);
}
