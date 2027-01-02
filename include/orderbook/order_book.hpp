#pragma once

#include <cstdint>

#include <algorithm>
#include <functional>   // std::greater
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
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
    std::vector<Trade> add_limit(const Order& incoming);

    std::optional<uint32_t> best_bid() const;
    std::optional<uint32_t> best_ask() const;

    // The order with this id as it now stands, or nullptr if not in the book.
    const Order* find(uint64_t id) const;

    bool cancel(uint64_t id);
    bool reduce(uint64_t id, uint32_t shares);
    bool replace(uint64_t old_id, const Order& new_order, std::vector<Trade>& out);

    bool add_resting(const Order& order);

private:
    // price -> queue of orders at that price, lowest price first
    std::map<uint32_t, std::list<Order>> asks_;

    // price -> queue of orders at that price, highest price first
    std::map<uint32_t, std::list<Order>, std::greater<uint32_t>> bids_;

    std::unordered_map<uint64_t, std::list<Order>::iterator> index_;

    void rest(const Order& order);

    /*
     * Book is the map (asks_ or bids_) to match against
     * Crosses is the function to takes resting level's price and incoming order's price to determine if they can trade
     */
    template <typename Book, typename Crosses>
    void match(Book& opposite, Crosses crosses, const Order& incoming, uint32_t& remaining, std::vector<Trade>& trades) {
        auto level_it = opposite.begin();
        while (!opposite.empty() && crosses(level_it->first, incoming.price) && remaining > 0) {
            auto& best = level_it->second;
            uint32_t trade_shares = std::min(remaining, best.begin()->shares);
            trades.push_back({best.begin()->id, incoming.id, best.begin()->price, trade_shares});
            best.begin()->shares -= trade_shares;
            remaining -= trade_shares;
            if (best.begin()->shares == 0) {
                index_.erase(best.begin()->id);
                best.erase(best.begin());
                if (best.empty()) {
                    opposite.erase(level_it);
                }
            }
            level_it = opposite.begin();
        }
    }
};

}  // namespace ob
