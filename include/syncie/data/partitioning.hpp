//
// Created by dmytro on 16.12.2026.
//

#pragma once

#include <boost/cobalt/task.hpp>

#include "PartitionedFile.hpp"

namespace syncie::data {

boost::cobalt::task<PartitionedFile>
partition_file(const std::filesystem::path &absolute_file_path);

}
