//
// Created by dmytro on 15.12.2026.
//

#pragma once

#include <filesystem>

#include "ByteOrderPattern.hpp"

namespace syncie::data {

// Classifies the byte-order pattern of the file as predictable or unpredictable.
ByteOrderPattern
analyze_byte_order_pattern(const std::filesystem::path& absolute_file_path);

}
