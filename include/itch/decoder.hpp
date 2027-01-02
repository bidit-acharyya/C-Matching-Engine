#pragma once

#include <cstdint>

#include <string>

namespace itch {
    struct AddOrder {
        uint16_t stock_locate;
        uint16_t tracking_num;
        uint64_t timestamp_ns;
        uint64_t order_ref;
        char side;
        uint32_t shares;
        std::string stock;
        uint32_t price;
    };

    struct OrderDelete {
        uint16_t stock_locate;
        uint16_t tracking_num;
        uint64_t timestamp_ns;
        uint64_t order_ref;
    };

    AddOrder decode_add_order(const uint8_t* msg);
    OrderDelete decode_order_delete(const uint8_t* msg);
}  // namespace itch