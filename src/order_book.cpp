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
        while (!asks_.empty() && best_ask() <= incoming.price && remaining > 0) {
            auto level_it = asks_.begin();
            auto& best_asks = level_it->second;
            uint32_t trade_shares = std::min(remaining, best_asks.begin()->shares);
            trades.push_back({best_asks.begin()->id, incoming.id, best_asks.begin()->price, trade_shares});
            best_asks.begin()->shares -= trade_shares;
            remaining -= trade_shares;
            if (best_asks.begin()->shares == 0) {
                index_.erase(best_asks.begin()->id);
                best_asks.erase(best_asks.begin());
                if (best_asks.empty()) {
                    asks_.erase(level_it);
                }
            }
        }
    }
    else {
        while (!bids_.empty() && best_bid() >= incoming.price && remaining > 0) {
            auto level_it = bids_.begin();
            auto& best_bids = level_it->second;
            uint32_t trade_shares = std::min(remaining, best_bids.begin()->shares);
            trades.push_back({best_bids.begin()->id, incoming.id, best_bids.begin()->price, trade_shares});
            best_bids.begin()->shares -= trade_shares;
            remaining -= trade_shares;
            if (best_bids.begin()->shares == 0) {
                index_.erase(best_bids.begin()->id);
                best_bids.erase(best_bids.begin());
                if (best_bids.empty()) {
                    bids_.erase(level_it);
                }
            }
        }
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