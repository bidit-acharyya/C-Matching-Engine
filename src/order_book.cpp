#include "orderbook/order_book.hpp"

#include <algorithm>
#include <iterator>

namespace ob {

    void OrderBook::rest(const Order& order) {
        if (order.side == Side::Buy) {
            auto& level = bids_[order.price];
            level.push_back(order);
            index_[order.id] = std::prev(level.end());
        } else {
            auto& level = asks_[order.price];
            level.push_back(order);
            index_[order.id] = std::prev(level.end());
        }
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
            Order remainder = incoming;
            remainder.shares = remaining;
            rest(remainder);  // call the member function to add the order to the book
        }
        return trades;
    }

    bool OrderBook::cancel(uint64_t id) {
        auto it = index_.find(id);
        if (it == index_.end()) {
            return false;
        }
        auto side = it->second->side;
        auto price = it->second->price;
        if (side == Side::Buy) {
            auto& level = bids_.find(price)->second;
            auto pos = it->second;
            level.erase(pos);
            index_.erase(it);
            if (level.empty()) {
                bids_.erase(price);
            }
        }
        else {
            auto& level = asks_.find(price)->second;
            auto pos = it->second;
            level.erase(pos);
            index_.erase(it);
            if (level.empty()) {
                asks_.erase(price);
            }
        }
        return true;
    }

    bool OrderBook::reduce(uint64_t id, uint32_t shares) {
        auto it = index_.find(id);
        if (it == index_.end() || it->second->shares < shares) {
            return false;
        }
        if (it->second->shares == shares) {
            return cancel(id);
        }
        it->second->shares -= shares;
        return true;
    }

    bool OrderBook::replace(uint64_t old_id, const Order& new_order, std::vector<Trade>& out) {
        auto old_it = index_.find(old_id);
        if (old_it == index_.end() || index_.find(new_order.id) != index_.end()) {
            return false;
        }
        Side side = old_it->second->side;
        cancel(old_id);
        Order order = new_order;
        order.side = side;
        out = add_limit(order);
        return true;
    }

    bool OrderBook::add_resting(const Order& order) {
        if (index_.find(order.id) != index_.end()) {
            return false;
        }
        rest(order);
        return true;
    }


}  // namespace ob