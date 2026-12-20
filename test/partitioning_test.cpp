//
// Created by dmytro on 20.12.2026.
//

#include <catch2/catch_test_macros.hpp>

#include <boost/cobalt/run.hpp>

#include <syncie/data/partitioning.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;
namespace cobalt = boost::cobalt;
using namespace syncie::data;

namespace {

struct TempDir {
    fs::path path;

    explicit TempDir(const std::string_view name)
        : path{fs::temp_directory_path() / name} {
        fs::remove_all(path);
        fs::create_directories(path);
    }

    ~TempDir() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }

    [[nodiscard]] fs::path
    create_pattern_file(const std::string_view filename, const std::size_t size, const std::uint64_t seed = 0x9e3779b97f4a7c15ULL) const {
        const fs::path file_path = path / filename;
        std::ofstream out{file_path, std::ios::binary};
        REQUIRE(out.is_open());

        std::vector<char> data(size);
        std::uint64_t state = seed;
        for (std::size_t i = 0; i < size; ++i) {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            data[i] = static_cast<char>(state & 0xFF);
        }

        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        out.flush();
        REQUIRE(out.good());
        return file_path;
    }
};

void
require_contiguous_coverage(const PartitionedFile& result, const fs::path& expected_path, const std::uint64_t expected_size) {
    REQUIRE(result.getFilePath() == expected_path);

    const auto& sectors = result.getSectors();
    if (expected_size == 0) {
        REQUIRE(sectors.empty());
        return;
    }

    REQUIRE_FALSE(sectors.empty());
    REQUIRE(sectors.front().start == 0);

    std::uint64_t expected_start = 0;
    for (const auto& sector : sectors) {
        REQUIRE(sector.length > 0);
        REQUIRE(sector.start == expected_start);
        REQUIRE(sector.end() == sector.start + sector.length - 1);
        expected_start += sector.length;
    }

    REQUIRE(expected_start == expected_size);
}

} // namespace

TEST_CASE("Content-Defined Chunking", "[cdc]") {
    const TempDir temp{"syncie_data_cdc_tests"};

    constexpr std::uint32_t min_sector = 2 * 1024;
    constexpr std::uint32_t max_sector = 64 * 1024;
    constexpr std::size_t buffer_size = max_sector * 2; // 128 KiB

    SECTION("Empty file produces no sectors") {
        const auto file = temp.create_pattern_file("empty.txt", 0);
        const auto result = cobalt::run(partition_file(file));

        require_contiguous_coverage(result, file, 0);
    }

    SECTION("File smaller than minimum sector size produces one sector") {
        constexpr std::size_t size = 500;
        const auto file = temp.create_pattern_file("tiny.txt", size);
        const auto result = cobalt::run(partition_file(file));

        require_contiguous_coverage(result, file, size);
        REQUIRE(result.getSectors().size() == 1);
    }

    SECTION("File smaller than internal buffer covers all bytes cleanly") {
        constexpr std::size_t size = 50 * 1024;
        const auto file = temp.create_pattern_file("medium.txt", size);
        const auto result = cobalt::run(partition_file(file));

        require_contiguous_coverage(result, file, size);
        for (std::size_t i = 0; i + 1 < result.getSectors().size(); ++i) {
            REQUIRE(result.getSectors()[i].length >= min_sector);
            REQUIRE(result.getSectors()[i].length <= max_sector);
        }
    }

    SECTION("Exact buffer size and buffer size + 1 boundaries") {
        for (const std::size_t size : {buffer_size, buffer_size + 1}) {
            const auto file = temp.create_pattern_file("boundary_" + std::to_string(size) + ".txt", size);
            const auto result = cobalt::run(partition_file(file));

            require_contiguous_coverage(result, file, size);
            for (std::size_t i = 0; i + 1 < result.getSectors().size(); ++i) {
                REQUIRE(result.getSectors()[i].length >= min_sector);
                REQUIRE(result.getSectors()[i].length <= max_sector);
            }
        }
    }

    SECTION("Multi-buffer file is partitioned deterministically within CDC bounds") {
        constexpr std::size_t size = 350 * 1024;
        const auto file = temp.create_pattern_file("large.txt", size);

        const auto first = cobalt::run(partition_file(file));
        const auto second = cobalt::run(partition_file(file));

        require_contiguous_coverage(first, file, size);
        REQUIRE(first.getSectors().size() > 1);
        REQUIRE(first.getSectors().size() == second.getSectors().size());

        for (std::size_t i = 0; i < first.getSectors().size(); ++i) {
            REQUIRE(first.getSectors()[i].start == second.getSectors()[i].start);
            REQUIRE(first.getSectors()[i].length == second.getSectors()[i].length);
            if (i + 1 < first.getSectors().size()) {
                REQUIRE(first.getSectors()[i].length >= min_sector);
                REQUIRE(first.getSectors()[i].length <= max_sector);
            }
        }
    }
}

TEST_CASE("Fixed-Size Chunking", "[fsc]") {
    const TempDir temp{"syncie_data_fsc_tests"};

    SECTION("Empty file produces no sectors") {
        const auto file = temp.create_pattern_file("empty.bin", 0);
        const auto result = cobalt::run(partition_file(file));

        require_contiguous_coverage(result, file, 0);
    }

    SECTION("Insignificant file (< 8 KiB) produces a single sector") {
        constexpr std::size_t size = 4'000;
        const auto file = temp.create_pattern_file("small.bin", size);
        const auto result = cobalt::run(partition_file(file));

        require_contiguous_coverage(result, file, size);
        REQUIRE(result.getSectors().size() == 1);
        REQUIRE(result.getSectors()[0].length == size);
    }

    SECTION("Micro file uses 8 KiB sectors with remainder in last sector") {
        constexpr std::size_t size = 20'000; // 8 KiB + 8 KiB + 3616
        const auto file = temp.create_pattern_file("micro.bin", size);
        const auto result = cobalt::run(partition_file(file));

        require_contiguous_coverage(result, file, size);
        REQUIRE(result.getSectors().size() == 3);
        REQUIRE(result.getSectors()[0].length == 8'192);
        REQUIRE(result.getSectors()[1].length == 8'192);
        REQUIRE(result.getSectors()[2].length == 3'616);
    }
}
