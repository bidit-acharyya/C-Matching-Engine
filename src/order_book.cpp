#include "orderbook/order_book.hpp"

namespace ob {

std::vector<Trade> OrderBook::add_limit(const Order&) { return {}; }
std::optional<uint32_t> OrderBook::best_bid() const { return std::nullopt; }
std::optional<uint32_t> OrderBook::best_ask() const { return std::nullopt; }
const Order* OrderBook::find(uint64_t) const { return nullptr; }

}  // namespace ob