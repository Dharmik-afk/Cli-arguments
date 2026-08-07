#pragma once

#include <cstddef>
#include <functional>
#include <string>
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

enum class ErrorType { OutOfRange, InvalidType, Conflict, Generic };

enum class ValueType { String, Boolean, Integer, Floating };

struct ValidationError {
  ErrorType type = ErrorType::Generic;
  std::string_view flag = "";
  std::string_view value = "";
  std::string_view context = "";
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

  ValueType value_type = ValueType::String;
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

inline std::string formatError(const ValidationError &err) {
  std::string out;

  switch (err.type) {
  case ErrorType::OutOfRange:
    out = "error: option '" + std::string(err.flag) + "': '" +
          std::string(err.value) + "' is out of range";
    if (!err.context.empty()) {
      out += " (" + std::string(err.context) + ")";
    }
    break;

  case ErrorType::InvalidType:
    out = "error: option '" + std::string(err.flag) + "': '" +
          std::string(err.value) + "' is not a valid " +
          std::string(err.context);
    break;

  case ErrorType::Conflict:
    out = "error: option '" + std::string(err.flag) +
          "' cannot be used with option '" + std::string(err.context) + "'";
    break;

  case ErrorType::Generic:
  default:
    out = "error: option '" + std::string(err.flag) +
          "': " + std::string(err.context);
    break;
  }

  out += "\nTry '--help' for more information.\n";
  return out;
}

} // namespace Cli
