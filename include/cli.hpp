#pragma once

#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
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

class ParsedArgs {
private:
  std::string_view program_name_ = "";
  std::vector<std::string_view> command_path_;
  std::unordered_map<std::string_view, std::string_view> flags_;
  std::vector<std::string_view> positionals_;
  std::vector<std::string_view> positional_names_;

  friend class ArgsParser;
  explicit ParsedArgs(
      std::string_view program_name, std::vector<std::string_view> command_path,
      std::unordered_map<std::string_view, std::string_view> flags,
      std::vector<std::string_view> positionals,
      std::vector<std::string_view> positional_names)
      : program_name_(program_name), command_path_(std::move(command_path)),
        flags_(std::move(flags)), positionals_(std::move(positionals)),
        positional_names_(std::move(positional_names)) {}

  std::optional<std::string_view> resolve_flag(std::string_view flag) const;
  static std::optional<long long> parse_integer(std::string_view value);
  static std::optional<double> parse_floating(std::string_view value);

public:
  std::optional<std::string_view> get(std::string_view flag) const {
    return resolve_flag(flag);
  }

  std::optional<std::string_view> get_string(std::string_view flag) const {
    return resolve_flag(flag);
  }

  std::optional<bool> get_bool(std::string_view flag) const;
  std::optional<int> get_int(std::string_view flag) const;
  std::optional<double> get_double(std::string_view flag) const;

  bool has(std::string_view flag) const { return flags_.contains(flag); }

  std::optional<std::string_view> get_positional(size_t index) const {
    if (index < positionals_.size()) {
      return positionals_[index];
    }
    return std::nullopt;
  }

  std::optional<std::string_view>
  get_positional_named(std::string_view name) const;

  bool is(std::string_view command) const;
  bool is(std::initializer_list<std::string_view> path) const;
  bool is(const std::vector<std::string_view> &path) const;

  std::string_view program_name() const { return program_name_; }
  const std::vector<std::string_view> &command_path() const {
    return command_path_;
  }
  std::optional<std::string_view> command_name() const {
    if (command_path_.empty())
      return std::nullopt;
    return command_path_.back();
  }
  size_t positional_count() const { return positionals_.size(); }
  const std::vector<std::string_view> &positional_names() const {
    return positional_names_;
  }
};

class ArgsParser {
private:
  Command root_;
  mutable ParseStatus status_ = ParseStatus::None;
  mutable std::string_view problem_context_ = "";
  mutable std::string_view program_name_ = "";
  mutable std::vector<std::string_view> help_path_;

  bool is_flag(std::string_view arg) const;
  const Option *find_option(const std::vector<Option> &options,
                            std::string_view arg) const;
  const Command *find_subcommand(const Command &scope,
                                 std::string_view arg) const;
  const Command *
  resolve_command(const std::vector<std::string_view> &path) const;
  std::vector<const Option *>
  collect_effective_options(const Command &scope) const;
  void
  record_flag(std::unordered_map<std::string_view, std::string_view> &flags,
              const Option &opt, std::string_view value) const;
  bool
  is_option_missing(const Option &opt,
                    const std::unordered_map<std::string_view, std::string_view>
                        &flags) const;
  void apply_fallbacks(
      const Command &scope,
      std::unordered_map<std::string_view, std::string_view> &flags) const;
  std::vector<std::string_view>
  positional_names_for(const Command &scope) const;

public:
  explicit ArgsParser(std::vector<Option> schema)
      : root_{"", "", "", "", {}, 0, {}, std::move(schema), {}} {}

  explicit ArgsParser(Command root_command) : root_(std::move(root_command)) {}

  std::optional<ParsedArgs> parse(int argc, char **argv) const;
  bool dispatch(const ParsedArgs &args) const;

  ParseStatus get_status() const { return status_; }
  std::string_view get_context() const { return problem_context_; }
  std::string_view get_program_name() const { return program_name_; }
  const std::vector<std::string_view> &get_help_path() const {
    return help_path_;
  }
  const Command &get_root_command() const { return root_; }
  const std::vector<Option> &get_schema() const { return root_.options; }
};

std::string handleError(const ArgsParser &parser);

enum class ErrorType { OutOfRange, InvalidType, Conflict, Generic };

struct ValidationError {
  ErrorType type = ErrorType::Generic;
  std::string_view flag = "";
  std::string_view value = "";
  std::string_view context = "";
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

  out += "\n\tTry '--help' for more information.\n";
  return out;
}

} // namespace Cli
