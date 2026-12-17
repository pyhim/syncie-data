//
// Created by dmytro on 16.12.2026.
//

#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

#include "PartitionedFile.hpp"

namespace syncie::data {

uint32_t
cdc_next_sector_length(std::span<const std::byte> data) noexcept;

PartitionedFile
fsc_partition_file(const std::filesystem::path& absolute_file_path);

}
