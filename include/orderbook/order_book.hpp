#pragma once
#include <cstdint>
#include <optional>
#include <vector>

namespace ob {

enum class Side : char { Buy = 'B', Sell = 'S' };

struct Order {
    uint64_t id;
    uint32_t shares;
    uint32_t price;   // ticks of $0.0001, as in ITCH: $10.01 is 100100
    Side side;
};

struct Trade {
    uint64_t resting_id;
    uint64_t incoming_id;
    uint32_t price;   // always the resting order's price
    uint32_t shares;
    bool operator==(const Trade&) const = default;
};

class OrderBook {
public:
    // Match `incoming` against the book; any unfilled remainder rests.
    std::vector<Trade> add_limit(const Order& incoming);

    std::optional<uint32_t> best_bid() const;
    std::optional<uint32_t> best_ask() const;

    // The order with this id as it now stands, or nullptr if not in the book.
    const Order* find(uint64_t id) const;
};

}  // namespace ob
