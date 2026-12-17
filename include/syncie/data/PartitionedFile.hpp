//
// Created by dmytro on 16.12.2026.
//

#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace syncie::data {

struct Sector {
    uint64_t start;
    uint32_t length;

    [[nodiscard]] uint64_t
    end() const {
        return start + length - 1;
    }
};

class PartitionedFile {
    std::filesystem::path file_path;
    std::vector<Sector> sectors;

public:
    PartitionedFile(std::filesystem::path file_path, std::vector<Sector> sectors);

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
