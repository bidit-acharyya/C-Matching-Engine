#include "itch/decoder.hpp"

namespace {
    uint16_t read_u16(const uint8_t* p) {
        // p[0] is the biggest byte, p[1] is the smallest
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }

    uint32_t read_u32(const uint8_t* p) {
        return static_cast<uint32_t>((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
    }

    uint64_t read_u48(const uint8_t* p) {
        return static_cast<uint64_t>(static_cast<uint64_t>(p[0]) << 40 | static_cast<uint64_t>(p[1]) << 32 | static_cast<uint64_t>(p[2]) << 24 | static_cast<uint64_t>(p[3]) << 16 | static_cast<uint64_t>(p[4]) << 8 | static_cast<uint64_t>(p[5]));
    }

    uint64_t read_u64(const uint8_t* p) {
        return static_cast<uint64_t>(static_cast<uint64_t>(p[0]) << 56 | static_cast<uint64_t>(p[1]) << 48 | static_cast<uint64_t>(p[2]) << 40 | static_cast<uint64_t>(p[3]) << 32 | static_cast<uint64_t>(p[4]) << 24 | static_cast<uint64_t>(p[5]) << 16 | static_cast<uint64_t>(p[6]) << 8 | static_cast<uint64_t>(p[7]));
    }
}

namespace itch {
    AddOrder decode_add_order(const uint8_t* msg) {
        AddOrder order;
        order.stock_locate = read_u16(msg + 1);
        order.tracking_num = read_u16(msg + 3);
        order.timestamp_ns = read_u48(msg + 5);
        order.order_ref = read_u64(msg + 11);
        order.side = msg[19];
        order.shares = read_u32(msg + 20);
        std::string stock = std::string(reinterpret_cast<const char*>(msg + 24), 8);
        stock.erase(stock.find_last_not_of(' ') + 1);
        order.stock = stock;
        order.price = read_u32(msg + 32);
        return order;
    }

    OrderDelete decode_order_delete(const uint8_t* msg) {
        OrderDelete order;
        order.stock_locate = read_u16(msg + 1);
        order.tracking_num = read_u16(msg + 3);
        order.timestamp_ns = read_u48(msg + 5);
        order.order_ref = read_u64(msg + 11);
        return order;
    }
}