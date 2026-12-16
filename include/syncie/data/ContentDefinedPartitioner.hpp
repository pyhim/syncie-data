//
// Created by dmytro on 16.12.2026.
//

#pragma once

#include <array>
#include <cstdint>

using std::uint64_t, std::size_t;

namespace syncie::data {

static consteval std::array<uint64_t, 256> generate_gear_table() noexcept {
    std::array<std::uint64_t, 256> table{};
    uint64_t state = 0x123456789abcdefULL;

    for (size_t i = 0; i < table.size(); ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        table[i] = state;
    }

    return table;
}

static constexpr auto gear_table = generate_gear_table();

static_assert(gear_table[0] == 4550888344034083252);
static_assert(gear_table[255] == 6511733027126335903);

class ContentDefinedPartitioner {

};

}
