//
// Created by dmytro on 16.12.2026.
//

#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>
#include <utility>

namespace syncie::data {

struct Sector final {
    size_t start;
    uint32_t length;

    [[nodiscard]] size_t
    end() const {
        return start + length - 1;
    }
};

class PartitionedFile final {
    std::filesystem::path file_path;
    std::vector<Sector> sectors;

public:
    PartitionedFile() = default;

    PartitionedFile(std::filesystem::path file_path, std::vector<Sector> sectors)
        : file_path{std::move(file_path)}, sectors{std::move(sectors)} {
    }

    [[nodiscard]] const std::filesystem::path &
    getFilePath() const {
        return file_path;
    }

    [[nodiscard]] const std::vector<Sector> &
    getSectors() const {
        return sectors;
    }
};

}
