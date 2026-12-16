//
// Created by dmytro on 16.12.2026.
//

#include <syncie/data/partitioning.hpp>

#include <array>

namespace syncie::data {

static consteval std::array<uint64_t, 256>
generate_gear_table() noexcept {
    std::array<uint64_t, 256> table{};
    uint64_t state = 0x123456789abcdefULL;

    for (uint64_t &i : table) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        i = state;
    }

    return table;
}

static constexpr auto gear_table = generate_gear_table();

static_assert(gear_table[0] == 4550888344034083252);
static_assert(gear_table[255] == 6511733027126335903);

uint32_t
cdc_next_sector_length(const std::span<const std::byte> data) noexcept {
    constexpr uint32_t min_size = 2 * 1024;  //  2 KB
    constexpr uint32_t avg_size = 8 * 1024;  //  8 KB
    constexpr uint32_t max_size = 64 * 1024; // 64 KB

    // Masks check the top bits of the 64-bit fingerprint
    constexpr uint64_t strict_mask = 0xFFFE000000000000ULL; // Top 15 bits must be 0
    constexpr uint64_t loose_mask  = 0xFFE0000000000000ULL; // Top 11 bits must be 0

    if (data.size() <= min_size) {
        return data.size();
    }

    const size_t limit = data.size() < max_size ? data.size() : max_size;
    const size_t normal_end = limit < avg_size ? limit : avg_size;

    // Skip hashing until 64 bytes before MIN_SIZE to warm up the sliding window
    uint32_t i = min_size - 64;
    uint64_t fingerprint = 0;

    const auto advance_sliding_window = [&]() {
        return (fingerprint << 1) + gear_table[static_cast<size_t>(data[i])];
    };

    for (; i < min_size; i++) {
        fingerprint = advance_sliding_window();
    }

    // Region 1: [MIN_SIZE, AVG_SIZE) -> harder to cut
    for (; i < normal_end; i++) {
        fingerprint = advance_sliding_window();
        if ((fingerprint & strict_mask) == 0) {
            return i + 1;
        }
    }

    // Region 2: [AVG_SIZE, MAX_SIZE) -> easier to cut
    for (; i < limit; i++) {
        fingerprint = advance_sliding_window();
        if ((fingerprint & loose_mask) == 0) {
            return i + 1;
        }
    }

    return limit;
}

}
