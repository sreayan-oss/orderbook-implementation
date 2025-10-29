#include <iostream> // For printing to console
#include <map>      // The core data structure for our book
#include <string>   // For order type strings
#include <functional> // For std::greater (to sort bids)

// Use an enum class for strong type-checking.
// This represents the "side" of the order.
enum class OrderType {
    BUY,
    SELL
};

// A struct to represent an incoming order.
// In a real system, this would be much more complex.
struct Order {
    int id;       // Unique order ID
    OrderType type; // BUY or SELL
    int price;    // Price level
    int quantity; // Amount to buy or sell

    // A constructor to easily create new orders
    Order(int p_id, OrderType p_type, int p_price, int p_quantity)
        : id(p_id), type(p_type), price(p_price), quantity(p_quantity) {}
};

// The main OrderBook class
class OrderBook {
private:
    // --- Data Structures ---
    
    // 1. Bids (Buy Orders)
    // We use std::map<int, int, std::greater<int>>
    // - Key (int): Price
    // - Value (int): Total quantity at that price
    // - std::greater<int>: This is crucial! It sorts the map keys
    //   from HIGH to LOW. For bids, the highest price is the "best bid".
    std::map<int, int, std::greater<int>> bids;

    // 2. Asks (Sell Orders)
    // We use std::map<int, int> (default sort)
    // - Key (int): Price
    // - Value (int): Total quantity at that price
    // - Default sort (std::less<int>): Sorts the map keys
    //   from LOW to HIGH. For asks, the lowest price is the "best ask".
    std::map<int, int> asks;

public:
    // --- Core Logic ---

    // This is the main function to process a new order.
    // It will either match the order or add it to the book.
    void add_order(const Order& order) {
        
        // We make a copy of the quantity to modify it.
        // (Since 'order' is a const reference)
        int remaining_quantity = order.quantity;

        if (order.type == OrderType::BUY) {
            // --- Process a New BUY Order ---
            
            // Check for matches against the 'asks' book
            // asks.begin() is the "best ask" (lowest price)
            // We loop as long as there's quantity left and
            // the book isn't empty and our price is high enough
            // to match the best ask.
            while (remaining_quantity > 0 && !asks.empty() && order.price >= asks.begin()->first) {
                
                auto best_ask_it = asks.begin(); // Iterator to the best ask
                int best_ask_price = best_ask_it->first;
                int best_ask_quantity = best_ask_it->second;

                // Determine how much we can trade
                int trade_quantity = std::min(remaining_quantity, best_ask_quantity);

                // Print the trade
                std::cout << "TRADE: " << trade_quantity << " @ " << best_ask_price << std::endl;

                // Update the remaining quantities
                remaining_quantity -= trade_quantity;
                best_ask_it->second -= trade_quantity; // Update the ask book

                // If the ask level is now empty, remove it from the map
                if (best_ask_it->second == 0) {
                    asks.erase(best_ask_it);
                }
            }

            // If there's any quantity left after matching,
            // add it to the 'bids' book.
            if (remaining_quantity > 0) {
                std::cout << "Adding " << remaining_quantity << " to Bids @ " << order.price << std::endl;
                bids[order.price] += remaining_quantity;
            }

        } else {
            // --- Process a New SELL Order ---

            // Check for matches against the 'bids' book
            // bids.begin() is the "best bid" (highest price)
            while (remaining_quantity > 0 && !bids.empty() && order.price <= bids.begin()->first) {
                
                auto best_bid_it = bids.begin();
                int best_bid_price = best_bid_it->first;
                int best_bid_quantity = best_bid_it->second;

                int trade_quantity = std::min(remaining_quantity, best_bid_quantity);

                // Trade happens at the price that was *on the book*
                std::cout << "TRADE: " << trade_quantity << " @ " << best_bid_price << std::endl;

                remaining_quantity -= trade_quantity;
                best_bid_it->second -= trade_quantity;

                if (best_bid_it->second == 0) {
                    bids.erase(best_bid_it);
                }
            }

            // If any quantity is left, add it to the 'asks' book.
            if (remaining_quantity > 0) {
                std::cout << "Adding " << remaining_quantity << " to Asks @ " << order.price << std::endl;
                asks[order.price] += remaining_quantity;
            }
        }
    }

    // --- Utility ---

    // A helper function to print the current state of the order book
    void print_book() {
        std::cout << "\n--- ORDER BOOK ---" << std::endl;

        // Print Asks (in reverse to show best ask at the bottom)
        std::cout << "ASKS (Price: Qty)" << std::endl;
        // We use rbegin() and rend() to iterate in reverse
        for (auto it = asks.rbegin(); it != asks.rend(); ++it) {
            std::cout << it->first << ": " << it->second << std::endl;
        }

        std::cout << "------------------" << std::endl;

        // Print Bids (already sorted high to low)
        std::cout << "BIDS (Price: Qty)" << std::endl;
        for (const auto& pair : bids) {
            std::cout << pair.first << ": " << pair.second << std::endl;
        }
        std::cout << "------------------\n" << std::endl;
    }
};


// --- Main function to drive the example ---
int main() {
    OrderBook book;

    std::cout << "Adding initial orders..." << std::endl;
    // Add some initial liquidity
    book.add_order(Order(1, OrderType::BUY, 99, 10));
    book.add_order(Order(2, OrderType::BUY, 98, 20));
    book.add_order(Order(3, OrderType::BUY, 100, 5));

    book.add_order(Order(4, OrderType::SELL, 101, 15));
    book.add_order(Order(5, OrderType::SELL, 102, 10));

    book.print_book();
    // The book should look like this:
    // ASKS
    // 102: 10
    // 101: 15
    // ---
    // BIDS
    // 100: 5
    // 99: 10
    // 98: 20

    // --- Test Matching 1: A BUY order that crosses the spread ---
    std::cout << "Test 1: Adding a BUY order for 20 @ 102" << std::endl;
    // This order should:
    // 1. Trade 15 @ 101 (wiping out that level)
    // 2. Trade 5 @ 102 (partially filling that level)
    // 3. Total traded: 20. Remaining on order: 0.
    book.add_order(Order(6, OrderType::BUY, 102, 20));
    
    book.print_book();
    // The book should now look like this:
    // ASKS
    // 102: 5  (10 - 5 = 5)
    // ---
    // BIDS
    // 100: 5
    // 99: 10
    // 98: 20

    // --- Test Matching 2: A SELL order that partially fills ---
    std::cout << "Test 2: Adding a SELL order for 12 @ 99" << std::endl;
    // This order should:
    // 1. Trade 5 @ 100 (wiping out that level)
    // 2. Trade 7 @ 99 (partially filling that level)
    // 3. Total traded: 12. Remaining on order: 0.
    book.add_order(Order(7, OrderType::SELL, 99, 12));

    book.print_book();
    // The book should now look like this:
    // ASKS
    // 102: 5
    // ---
    // BIDS
    // 99: 3   (10 - 7 = 3)
    // 98: 20

    // --- Test Matching 3: A SELL order that rests on the book ---
    std::cout << "Test 3: Adding a SELL order for 10 @ 103" << std::endl;
    // This order's price (103) is higher than the best bid (99),
    // so it will not match. It will be added to the ask book.
    book.add_order(Order(8, OrderType::SELL, 103, 10));

    book.print_book();
    // The book should now look like this:
    // ASKS
    // 103: 10  <- New order
    // 102: 5
    // ---
    // BIDS
    // 99: 3
    // 98: 20

    return 0;
}