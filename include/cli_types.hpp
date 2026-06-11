#pragma once

#include <functional>
#include <string_view>
#include <vector>

namespace Cli {

class ParsedArgs;

enum class ParseStatus {
  None,
  HelpRequested,
  UnknownArgument,
  UnknownCommand,
  MissingValue,
  MissingRequired,
  MissingCommand,
  InvalidValue
};

struct Option {
  std::string_view short_flag = "";
  std::string_view long_flag = "";
  std::vector<std::string_view> aliases{};
  std::string_view description = "";
  std::string_view default_value = "";
  std::string_view env_var = "";
  std::string_view value_name = "value";
  bool has_value = false;
  bool is_required = false;
};

struct Command {
  std::string_view name = "";
  std::string_view description = "";
  std::string_view category = "";
  std::string_view default_subcommand = "";
  std::vector<std::string_view> positional_names{};
  std::size_t required_positionals = 0;
  std::function<void(const ParsedArgs &)> handler{};
  std::vector<Option> options{};
  std::vector<Command> subcommands{};
};

} // namespace Cli
