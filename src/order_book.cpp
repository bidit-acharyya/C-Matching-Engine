#include "orderbook/order_book.hpp"

namespace ob {

std::vector<Trade> OrderBook::add_limit(const Order& incoming) {
    if (incoming.side == Side::Buy) {
        auto& level = bids_[incoming.price];
        level.push_back(incoming);
        index_[incoming.id] = std::prev(level.end());
    } else {
        auto& level = asks_[incoming.price];
        level.push_back(incoming);
        index_[incoming.id] = std::prev(level.end());
    }
    return std::vector<Trade>{};
}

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

}  // namespace ob