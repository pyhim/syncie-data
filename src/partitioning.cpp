//
// Created by dmytro on 16.12.2026.
//

#include <syncie/data/partitioning.hpp>
#include <syncie/data/classification.hpp>

#include <boost/cobalt/promise.hpp>
#include <boost/cobalt/generator.hpp>
#include <boost/asio/stream_file.hpp>
#include <boost/asio/read.hpp>

#include <array>
#include <utility>
#include <cstddef>
// ReSharper disable once CppUnusedIncludeDirective
#include <cstdint>
#include <cmath>
#include <cstring>

namespace fs = std::filesystem;
namespace cobalt = boost::cobalt;
namespace asio = boost::asio;

using std::size_t, std::uint64_t, std::uint32_t;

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

namespace cdc {
    static constexpr uint32_t sector_min_size = 2 * 1024;  //  2 KB
    static constexpr uint32_t sector_avg_size = 8 * 1024;  //  8 KB
    static constexpr uint32_t sector_max_size = 64 * 1024; // 64 KB
}

static uint32_t
cdc_next_sector_length(const std::byte *data, const int64_t data_size) noexcept {
    using namespace cdc;

    // Masks check the top bits of the 64-bit fingerprint
    constexpr uint64_t strict_mask = 0xFFFE000000000000ULL; // Top 15 bits must be 0
    constexpr uint64_t loose_mask  = 0xFFE0000000000000ULL; // Top 11 bits must be 0

    if (data_size <= sector_min_size) {
        return data_size;
    }

    const size_t limit = data_size < sector_max_size ? data_size : sector_max_size;
    const size_t normal_end = limit < sector_avg_size ? limit : sector_avg_size;

    // Skip hashing until 64 bytes before MIN_SIZE to warm up the sliding window
    uint32_t i = sector_min_size - 64;
    size_t fingerprint = 0;

    const auto advance_sliding_window = [&]() {
        return (fingerprint << 1) + gear_table[static_cast<size_t>(data[i])];
    };

    for (; i < sector_min_size; i++) {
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

static cobalt::promise<PartitionedFile>
cdc_partition_file(const fs::path &absolute_file_path) {
    const auto executor = co_await cobalt::this_coro::executor;

    asio::stream_file file{executor, absolute_file_path.c_str(), asio::file_base::read_only};
    const auto file_size = static_cast<int64_t>(fs::file_size(absolute_file_path));

    if (file_size == 0) {
        co_return PartitionedFile{absolute_file_path, {}};
    }

    std::vector<Sector> sectors{};
    sectors.reserve(1 + (file_size - 1) / cdc::sector_avg_size);

    constexpr int64_t default_buffer_size = cdc::sector_max_size * 2;
    const int64_t buffer_size = std::min(default_buffer_size, file_size);
    const auto buffer = std::make_unique<std::byte[]>(buffer_size);
    size_t bytes_read_count = co_await asio::async_read(file, asio::buffer(buffer.get(), buffer_size));
    int64_t partitioning_offset = 0;
    int64_t file_offset = buffer_size;
    int64_t buffer_cursor = 0;
    auto bytes_in_buffer_count = static_cast<int64_t>(bytes_read_count);

    // Read the file but skip the final read that will contain EOF
    while (partitioning_offset < file_size - buffer_size) {
        while (bytes_in_buffer_count >= cdc::sector_max_size) {
            const uint32_t sector_length = cdc_next_sector_length(buffer.get() + buffer_cursor, bytes_in_buffer_count);
            const size_t sector_start = partitioning_offset;

            sectors.emplace_back(sector_start, sector_length);

            partitioning_offset += sector_length;
            buffer_cursor += sector_length;
            bytes_in_buffer_count -= sector_length;
        }

        // Copy the leftover bytes from the end of the buffer to the beginning
        std::memcpy(buffer.get(), buffer.get() + buffer_cursor, bytes_in_buffer_count);

        const int64_t to_read = std::min(buffer_size - bytes_in_buffer_count, file_size - file_offset);
        bytes_read_count = co_await asio::async_read(file,
            asio::buffer(buffer.get() + bytes_in_buffer_count, static_cast<size_t>(to_read))
        );
        bytes_in_buffer_count += static_cast<int64_t>(bytes_read_count);
        buffer_cursor = 0;
        file_offset += static_cast<int64_t>(bytes_read_count);
    }

    while (bytes_in_buffer_count > 0) {
        const size_t sector_start = partitioning_offset;
        const uint32_t sector_length = cdc_next_sector_length(buffer.get() + buffer_cursor, bytes_in_buffer_count);

        sectors.emplace_back(sector_start, sector_length);

        partitioning_offset += sector_length;
        buffer_cursor += sector_length;
        bytes_in_buffer_count -= sector_length;
    }

    co_return PartitionedFile{absolute_file_path, std::move(sectors)};
}

static uint32_t
evaluate_optimal_sector_length(const FileSizeTier file_size_tier) noexcept {
    switch (file_size_tier) {
        case FileSizeTier::Micro:    return 8'192; // 8 KiB
        case FileSizeTier::Tiny:     return 65'536; // 64 KiB
        case FileSizeTier::Small:    return 262'144; // 256 KiB
        case FileSizeTier::Medium:   return 786'432; // 768 KiB
        case FileSizeTier::Big:      return 1'572'864; // 1.5 MiB
        case FileSizeTier::Large:    return 4'194'304; // 4 MiB
        case FileSizeTier::Gigantic: return 16'777'216; // 16 MiB
        default: return 0;
    }
}

static PartitionedFile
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

    const uint32_t sector_count = 1 + (file_size - 1) / default_sector_length;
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

cobalt::task<PartitionedFile>
partition_file(const std::filesystem::path &absolute_file_path) {
    switch (analyze_byte_order_pattern(absolute_file_path)) {
        case ByteOrderPattern::predictable:
            co_return co_await cdc_partition_file(absolute_file_path);
        case ByteOrderPattern::unpredictable:
            co_return fsc_partition_file(absolute_file_path);
    }
    std::unreachable();
}
}
