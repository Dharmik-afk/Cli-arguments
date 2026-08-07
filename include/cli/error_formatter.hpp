#pragma once

#include <string>

#include "cli_types.hpp"
#include "parse_result.hpp"

namespace Cli {

std::string format_parse_error(const Command &root, const ParseResult &result);

} // namespace Cli
