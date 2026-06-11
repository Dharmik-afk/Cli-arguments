#pragma once

#include <initializer_list>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Cli {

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

} // namespace Cli
