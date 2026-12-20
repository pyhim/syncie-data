//
// Created by dmytro on 15.12.2026.
//

#pragma once

#include <filesystem>

namespace syncie::data {

enum class ByteOrderPattern {
    unpredictable = 0,
    predictable = 1,
};

enum class FileSizeTier {
    // File size is less than 8KB and ineligible for fragmentation.
    Insignificant,
    // From 8KB to 512KB.
    Micro,
    // From 512KB to 4M.
    Tiny,
    // From 4MB to 16MB.
    Small,
    // From 16MB to 48MB.
    Medium,
    // From 48MB to 96MB.
    Big,
    // From 96MB to 256MB.
    Large,
    // Bigger than 256MB.
    Gigantic
};

// Classifies the byte-order pattern of the file as predictable or unpredictable.
ByteOrderPattern
analyze_byte_order_pattern(const std::filesystem::path& absolute_file_path);

FileSizeTier
classify_file_size(uintmax_t file_size) noexcept;

}
