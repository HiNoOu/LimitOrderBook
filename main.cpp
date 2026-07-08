#include "OrderBook.hpp"

int main() {
    OrderBook ob;

    std::cout << "--- Populating Order Book with Resting Limit Orders ---" << std::endl;
    // Add two sellers at $10.01 (1001)
    ob.addOrder(1, 1001, 100, false); // Order 1: Sell 100 @ $10.01 (Time priority 1)
    ob.addOrder(2, 1001, 150, false); // Order 2: Sell 150 @ $10.01 (Time priority 2)
    // Add one seller at $10.02 (1002)
    ob.addOrder(3, 1002, 200, false); // Order 3: Sell 200 @ $10.02

    std::cout << "--- Executing an Aggressive Market Buy Order ---" << std::endl;
    // An aggressive buyer wants 300 shares right now!
    // This should consume ALL of Order 1 (100), ALL of Order 2 (150), and 50 shares of Order 3.
    ob.matchMarketOrder(300, true);

    std::cout << "--- Testing Cancellation After Matches ---" << std::endl;
    // Trying to cancel Order 1 should do nothing safely because it was completely filled!
    ob.cancelOrder(1); 
    
    // Order 3 still has 150 shares left, cancelling it should remove it cleanly
    ob.cancelOrder(3);

    std::cout << "Order Book system executed cleanly!" << std::endl;
    return 0;
}

