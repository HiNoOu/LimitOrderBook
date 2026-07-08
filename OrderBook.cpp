#include "OrderBook.hpp"

"""Functional Logic:

The engine must execute four sequential steps to handle this:
1.Determine the side: Check if its a Buy (isBuy == true) or a Sell. This tells us whether to look in the bidTree or the askTree.
2.Find or Create the Price Level: Check if a Limit object already exists in the sorted tree for that specific price. 
    If it doesnt exist, we must create a brand-new Limit container and slot it into our directory.
3. Insert the Order Node: Append our new Order data to the very back (push_back) of that price level's std::list. 
    This guarantees Time Priority.
4.Register with the Lookup Table: Take the memory address (iterator) of where that order landed inside the list,
     and store it in our global orderMap using its orderId as the key. This guarantees $O(1)$ constant time lookup for 
     future cancellations.
"""

void OrderBook::addOrder(uint64_t id, uint32_t price, uint32_t qty, bool isBuy)
{
    Order newOrder = {id, price, qty, qty, isBuy};

    if(isBuy) //shorthand for ==true
    {
        Limit& priceLevel = bidtree[price]; 
        """
        this means we are creating a Reference (an alias) to the original object inside the map. 
        If we forgot the &, C++ would make a completely detached copy of the Limit object, 
        and our edits would never save inside the main bidTree directory

        The Ampersand (&): This denotes a Reference. Think of a reference as an alias or a direct nickname for an existing variable
        in memory. By writing Limit& priceLevel, 
        you are saying: Dont copy this data. Let priceLevel be a direct portal to the exact object inside the bidTree.

        The [] Operator on Maps: In C++, when you use bidTree[price], the map checks if the price key already exists.

        If it does exist, it returns the Limit object sitting at that price.
        If it does not exist, the map instantly creates a brand-new, empty Limit object, 
        inserts it into the tree at that price, and then returns it."""

        if(priceLevel.price == 0)
        {
            priceLevel.price = price;
        }

        priceLevel.orders.pushback(newOrder); //pushes to end of list
        priceLevel.totalVolume+=qty;

        orderMap[id] = std::prev(priceLevel.orders.end()); 

        """
        In C++, the .end() function of a list doesn't actually point to the last item. 
        It points to the empty space just past the last item (used as a boundary marker).
        By wrapping it in std::prev(), we tell the computer to take one step backward. 
        This lands us perfectly on the exact Node we just inserted at the back of the queue. 
        We immediately store that precious memory address into our orderMap lookup table."""
    }
}

void OrderBook::cancelOrder(uint64_t id)
{
    auto it = orderMap.find(id);

    """
    In modern C++, writing out full iterator types for maps can get incredibly long and messy 
    (e.g., std::unordered_map<uint64_t, std::list<Order>::iterator>::iterator). 
    The auto keyword tells the compiler to automatically deduce the exact data type for you on the fly."""

    if(it == orderMap.end()) //if not found 
    {
        return; 
    }

    std::list<Order>::iterator orderListIt = it->second; // it -> first --> id , it -> second --> value

    // Extract order details directly from the node via our iterator
    uint32_t price = orderListIt->price;
    uint32_t qty = orderListIt->currentQty;
    bool isBuy = orderListIt->isBuy;

    // Step 3: Find the correct price level drawer and subtract the volume
    if (isBuy) {
        Limit& priceLevel = bidTree[price];
        priceLevel.totalVolume -= qty;
        
        // Erase the node from the list instantly using its iterator
        priceLevel.orders.erase(orderListIt);
        
        // Clean up: If that price level list is now completely empty, delete the whole level
        if (priceLevel.orders.empty()) {
            bidTree.erase(price);
        }
    } 

    """
    If a trader cancels the very last remaining order at a specific price (e.g., the last order at $10.25), 
    that Limit object's list becomes completely empty. If we leave it there, 
    our bidTree will accumulate thousands of empty price levels over time, 
    bloating our memory and slowing down searches. 
    Proactively wiping out empty levels keeps the system incredibly lightweight."""

    else {
        Limit& priceLevel = askTree[price];
        priceLevel.totalVolume -= qty;
        
        priceLevel.orders.erase(orderListIt);
        
        if (priceLevel.orders.empty()) {
            askTree.erase(price);
        }
    }

    // Step 4: Wipe the Order ID from our global lookup map entirely
    orderMap.erase(it);
}

void OrderBook::matchMarketOrder(uint32_t qty, bool isBuy) {
    uint32_t remainingQty = qty;

    if (isBuy) { // Incoming Market Buy matches against resting Asks (Sells)
        // Loop while we still need shares AND there are sellers available in the book
        while (remainingQty > 0 && !askTree.empty()) {
            // askTree.begin() always gives us the absolute lowest/best sell price level
            auto bestAskIt = askTree.begin();
            Limit& priceLevel = bestAskIt->second; 

            // Loop through the orders at this specific price level
            while (remainingQty > 0 && !priceLevel.orders.empty()) {
                // Grab the oldest order at the front of the queue (Time Priority)
                Order& restingOrder = priceLevel.orders.front();

                """
                    This built-in method returns a reference to the very first element in the std::list. 
                    Because we use .push_back() to add orders, the front element is guaranteed to be the oldest, 
                    preserving Time Priority."""

                if (restingOrder.currentQty <= remainingQty) {
                    // Scenario B: We completely consume this resting order
                    remainingQty -= restingOrder.currentQty;
                    priceLevel.totalVolume -= restingOrder.currentQty;

                    // Wipe this fully filled order from our global direct lookup map
                    orderMap.erase(restingOrder.orderID);

                    // Remove it from the FIFO queue
                    priceLevel.orders.pop_front();
                } 
                else {
                    // Scenario A: The resting order can fully satisfy the remaining market order
                    restingOrder.currentQty -= remainingQty;
                    priceLevel.totalVolume -= remainingQty;
                    remainingQty = 0; // Market order is fully satisfied!
                }
            }

            // Cleanup: If the entire price level was wiped out, delete it from the sorted tree
            if (priceLevel.orders.empty()) {
                askTree.erase(bestAskIt);
            }
        }
    }
    else {
        // Opposite logic: Incoming Market Sell matches against resting Bids (Buys)
        while (remainingQty > 0 && !bidTree.empty()) {
            auto bestBidIt = bidTree.begin(); // Highest buy price level
            Limit& priceLevel = bestBidIt->second;

            while (remainingQty > 0 && !priceLevel.orders.empty()) {
                Order& restingOrder = priceLevel.orders.front();

                if (restingOrder.currentQty <= remainingQty) {
                    remainingQty -= restingOrder.currentQty;
                    priceLevel.totalVolume -= restingOrder.currentQty;
                    orderMap.erase(restingOrder.orderID);
                    priceLevel.orders.pop_front();

                    

                    """ This deletes the very first element of the list and shifts the head of the list to the next node.
                     Like .erase(), this is a lightning-fast $O(1)$ constant time operation native to linked lists."""

            
                } 
                else {
                    restingOrder.currentQty -= remainingQty;
                    priceLevel.totalVolume -= remainingQty;
                    remainingQty = 0;
                }
            }

            if (priceLevel.orders.empty()) {
                bidTree.erase(bestBidIt);
            }
        }
    }
}

