#include "orderbook/order_book.hpp"

namespace ob {

    std::optional<uint32_t> OrderBook::best_bid() const {
        if (!bids_.empty()) {
            return bids_.begin()->first;
        }
        return std::nullopt;
    }

    std::optional<uint32_t> OrderBook::best_ask() const {
        if (!asks_.empty()) {
            return asks_.begin()->first;
        }
        return std::nullopt;
    }

    const Order* OrderBook::find(uint64_t id) const {
        auto it = index_.find(id);
        if (it != index_.end()) {
            return &(*it->second);
        }
        return nullptr;
    }

    std::vector<Trade> OrderBook::add_limit(const Order& incoming) {
        uint32_t remaining = incoming.shares;
        std::vector<Trade> trades;
        if (incoming.side == Side::Buy) {
            match(asks_, [](uint32_t ask_price, uint32_t bid_price) { return bid_price >= ask_price; }, incoming, remaining, trades);
        }
        else {
            match(bids_, [](uint32_t bid_price, uint32_t ask_price) { return ask_price <= bid_price; }, incoming, remaining, trades);
        }
        if (remaining > 0) {
            Order rest = incoming;
            rest.shares = remaining;
            if (incoming.side == Side::Buy) {
                auto& level = bids_[rest.price];
                level.push_back(rest);
                index_[rest.id] = std::prev(level.end());
            } else {
                auto& level = asks_[rest.price];
                level.push_back(rest);
                index_[rest.id] = std::prev(level.end());
            }
        }
        return trades;
    }

}  // namespace ob