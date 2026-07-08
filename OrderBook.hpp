#include <cstdint>   //for fixed size integer functions --> why? --> int size varies per OS --> HFT needs fixed memory sizes
#include <list> 
#include <unordered_map> //hash map
#include <map> // trees
#include <functional> //std::greater and std::less

''' Key Points About std::list
Type: Doubly linked list container.
Namespace: std (so you use std::list unless you using namespace std;).
Advantages:
Fast insertion and deletion anywhere in the list (O(1) if you already have the iterator).
No reallocation like std::vector.
Disadvantages:
No random access (cannot do list[i]).
More memory overhead than vector or deque.'''


struct Order    //struct is a public class in c++ and since Order is data bundle to be passed --> use for lightweight compact clean code
{
    uint64_t orderID; //unsigned 64 bit integer --> 18,446,744,073,709,551,615$ unique order IDs 
    uint32_t price;   //stores fixed point math --> $10.25-->1025
    uint32_t initialQty;
    uint32_t currentQty; //distinction made in case partial matching is done so that initialQty can be used for audit logs and reporting
    bool isBuy; //true --> Buy order (BID), false --> sell order (ASK)
};

"""[ Behind-the-Scenes Node Wrapper ]
    |  • Pointer to Previous Node    |
    |  • Our Order Struct Data       |
    |  • Pointer to Next Node        |]"""


class Limit  //container to group all order structs with same price --> FIFO (first in first out)
{
public:
    uint32_t price;
    uint64_t totalVolume; // why have this when we can add --> O(n) operation --> having this to update makes it O(1)
    std::list<Order> orders; //FIFO doubly linked list of orders 

    """Every time a new order at this price arrives, we will push it to the back of this list. 
The order at the very front 
(orders.front()) is always the oldest, meaning it has the highest time priority.""" 
    
    //constructor to initialize a price level
    Limit(uint32_t priceLevel)
    : price(priceLevel), totalVolume(0) {}  
    
    '''It is the most efficient way to assign 
    starting values to your class variables the exact moment the object is allocated in memory.'''
};

"""
Limit Object (price = 1025, totalVolume = 450)
   |
   +--> orders (std::list) 
        [Head/First Priority] -> Order A (100) <-> Order B (200) <-> Order C (150) -> [Tail]
"""

class OrderBook //Now we are going to build the main brain of the system: the OrderBook class. This is where we use the std::map (trees) and std::unordered_map (hash map) to tie those components together.
{  
    private: //sorted price directories
        std::map<uint32_t, Limit, std::greater<uint32_t>> bidTree;  
        std::map<uint32_t, Limit, std::less<uint32_t>> askTree;

        """
        But for Bids (Buys), we want the highest price at the very front.
        Passing std::greater<uint32_t> as the third argument overrides the map's behavior.
        It forces the map to automatically shuffle its structure so that the largest integer price
        is always at the absolute top (bidTree.begin()).

        By default, a C++ std::map sorts its keys from lowest to highest. 
        That works perfectly for the askTree (Sells), because we want the cheapest sell orders at the very front.
        """

        // 2. The Global Direct-Lookup Map (The Secret Sauce)
        // Maps an OrderID directly to its memory position inside a Limit's list
 
        std::unordered_map<uint64_t, std::list<Order>::iterator> orderMap;

        """
        What is it? In C++, you can't easily use raw hardware pointers (like 0x7fff5fbff618) 
        to point inside standard container classes. Instead, the STL provides Iterators.

        An iterator is a smart pointer object that knows exactly how to navigate a specific container.

        By storing std::list<Order>::iterator as the Value in our hash map, the orderMap is keeping track 
        of the exact physical node slot where each order is resting inside its Limit list.
        """

    public:
        void addOrder(uint64_t id, uint32_t price, uint32_t qty, bool isBuy);
        void cancelOrder(uint64_t id);
        void matchMarketOrder(uint32_t qty, bool isBuy);

};


"""
A HashMap is a data structure that stores elements as key-value pairs 
and uses a hash function to map each key to a specific bucket for fast access. 
In C++, the std::unordered_map from the Standard Template Library (STL) is the typical implementation of a hash map, 
providing average O(1) time complexity for insertion, search, and deletion.

Unlike std::map (which is ordered and implemented as a Red Black tree with O(log N) complexity), 
unordered_map does not maintain order — elements are stored based on their hash values.
"""

"""
orderMap (std::unordered_map)
                       [Key: ID 8549] 
                             |
                             | (instantly points to...)
                             v
bidTree (std::map)  -->  Limit Object  -->  std::list<Order>
[$10.25 Level]          [price=1025]        [Order A] <-> [Order 8549] <-> [Order C]"""


"""
