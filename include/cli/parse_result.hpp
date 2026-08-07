#pragma once

#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "cli_types.hpp"
#include "parsed_args.hpp"

namespace Cli {

struct ParseResult {
  ParseStatus status = ParseStatus::None;

  std::string_view program_name = "";
  std::string_view context = "";

  std::vector<std::string_view> help_path{};

  std::optional<ValidationError> validation_error{};
  std::optional<ParsedArgs> args{};

  bool ok() const { return status == ParseStatus::None && args.has_value(); }

  bool help_requested() const { return status == ParseStatus::HelpRequested; }
};

} // namespace Cli
