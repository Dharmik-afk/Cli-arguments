#pragma once

#include <string_view>
#include <utility>
#include <vector>

#include "cli_types.hpp"
#include "command_resolver.hpp"
#include "parse_result.hpp"
#include "parsed_args.hpp"

namespace Cli {

class ArgsParser {
public:
  explicit ArgsParser(std::vector<Option> schema);
  explicit ArgsParser(Command root_command);

  ParseResult parse(int argc, char **argv) const;

  bool dispatch(const ParsedArgs &args) const;

  const Command &get_root_command() const { return root_; }

  const std::vector<Option> &get_schema() const { return root_.options; }

private:
  Command root_;
};

} // namespace Cli
