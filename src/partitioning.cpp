//
// Created by dmytro on 16.12.2026.
//

#include <syncie/data/partitioning.hpp>

#include <array>

#include <syncie/data/classification.hpp>

namespace fs = std::filesystem;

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

static uint32_t evaluate_optimal_sector_length(const FileSizeTier file_size_tier) noexcept {
    switch (file_size_tier) {
        case FileSizeTier::Micro:    return 8'192; // 8 KiB
        case FileSizeTier::Tiny:     return 65'536; // 64 KiB
        case FileSizeTier::Small:    return 262'144; // 256 KiB
        case FileSizeTier::Medium:   return 786'432; // 768 KiB
        case FileSizeTier::Big:      return 1'572'864; // 1.5 MiB
        case FileSizeTier::Large:    return 4'194'304; // 4 MiB
        case FileSizeTier::Gigantic: return 16'77'7216; // 16 MiB
        default: return 0;
    }
}

PartitionedFile
fsc_partition_file(const fs::path &absolute_file_path) {
    const auto file_size = fs::file_size(absolute_file_path);

    if (file_size == 0) {
        return PartitionedFile{absolute_file_path, {}};
    }

    const auto file_size_tier = classify_file_size(file_size);

    const uint32_t default_sector_length =
        file_size_tier == FileSizeTier::Insignificant ?
        file_size :
        evaluate_optimal_sector_length(file_size_tier);

    const uint32_t sector_count =
        std::ceil(static_cast<double>(file_size) / default_sector_length); // NOLINT(*-narrowing-conversions)
    std::vector<Sector> sectors{sector_count};

    size_t i = 0;
    uint64_t offset = 0;
    for (; i < sector_count - 1; i++, offset += default_sector_length) {
        auto &[start, length] = sectors[i];
        start = offset;
        length = default_sector_length;
    }

    const uint32_t last_sector_length = file_size - offset;
    auto &[start, length] = sectors[i];
    start = offset;
    length = last_sector_length;

    return PartitionedFile{absolute_file_path, std::move(sectors)};
}

}
