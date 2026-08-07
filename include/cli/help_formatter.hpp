#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "cli_types.hpp"

namespace Cli {

std::string format_help(const Command &root, std::string_view program_name,
                        const std::vector<std::string_view> &help_path);

} // namespace Cli
