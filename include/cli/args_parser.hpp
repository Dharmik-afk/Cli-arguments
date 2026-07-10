#pragma once

#include "cli_types.hpp"
#include "parsed_args.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Cli {

class ArgsParser {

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
  friend ArgsParser cmd(Command);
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
