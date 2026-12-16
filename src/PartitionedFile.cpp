//
// Created by dmytro on 16.12.2026.
//

#include <syncie/data/PartitionedFile.hpp>
#include <utility>

namespace syncie::data {

PartitionedFile::PartitionedFile(std::filesystem::path file_path, std::vector<Sector> sectors)
    : file_path{std::move(file_path)}, sectors{std::move(sectors)} {
}

}
