#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "value_conversion.hpp"

namespace Cli {

class ArgsParser;

class ParsedArgs {
private:
  std::string_view program_name_ = "";

  std::vector<std::string_view> command_path_;

  // canonical option name -> value
  std::unordered_map<std::string_view, std::string_view> values_;

  // alias -> canonical option name
  std::unordered_map<std::string_view, std::string_view> aliases_;

  std::vector<std::string_view> positionals_;
  std::vector<std::string_view> positional_names_;

  friend class ArgsParser;

  explicit ParsedArgs(
      std::string_view program_name, std::vector<std::string_view> command_path,
      std::unordered_map<std::string_view, std::string_view> values,
      std::unordered_map<std::string_view, std::string_view> aliases,
      std::vector<std::string_view> positionals,
      std::vector<std::string_view> positional_names)
      : program_name_(program_name), command_path_(std::move(command_path)),
        values_(std::move(values)), aliases_(std::move(aliases)),
        positionals_(std::move(positionals)),
        positional_names_(std::move(positional_names)) {}

  std::optional<std::string_view> resolve_flag(std::string_view flag) const {
    auto alias_it = aliases_.find(flag);
    const std::string_view canonical =
        (alias_it != aliases_.end()) ? alias_it->second : flag;

    auto value_it = values_.find(canonical);
    if (value_it == values_.end()) {
      return std::nullopt;
    }

    return value_it->second;
  }

public:
  std::optional<std::string_view> get(std::string_view flag) const {
    return resolve_flag(flag);
  }

  std::optional<std::string_view> get_string(std::string_view flag) const {
    return resolve_flag(flag);
  }

  std::optional<bool> get_bool(std::string_view flag) const {
    auto value = resolve_flag(flag);
    if (!value) {
      return std::nullopt;
    }

    if (is_true_like(*value)) {
      return true;
    }

    if (is_false_like(*value)) {
      return false;
    }

    return std::nullopt;
  }

  std::optional<int> get_int(std::string_view flag) const {
    auto value = resolve_flag(flag);
    if (!value) {
      return std::nullopt;
    }

    auto parsed = parse_integer(*value);
    if (!parsed) {
      return std::nullopt;
    }

    if (*parsed < std::numeric_limits<int>::min() ||
        *parsed > std::numeric_limits<int>::max()) {
      return std::nullopt;
    }

    return static_cast<int>(*parsed);
  }

  std::optional<double> get_double(std::string_view flag) const {
    auto value = resolve_flag(flag);
    if (!value) {
      return std::nullopt;
    }

    return parse_floating(*value);
  }

  bool has(std::string_view flag) const {
    return resolve_flag(flag).has_value();
  }

  std::optional<std::string_view> get_positional(std::size_t index) const {
    if (index < positionals_.size()) {
      return positionals_[index];
    }

    return std::nullopt;
  }

  std::optional<std::string_view>
  get_positional_named(std::string_view name) const {
    auto it =
        std::find(positional_names_.begin(), positional_names_.end(), name);

    if (it == positional_names_.end()) {
      return std::nullopt;
    }

    const std::size_t index =
        static_cast<std::size_t>(it - positional_names_.begin());

    if (index >= positionals_.size()) {
      return std::nullopt;
    }

    return positionals_[index];
  }

  bool is(std::string_view command) const {
    return command_path_.size() == 1 && command_path_.front() == command;
  }

  bool is(std::initializer_list<std::string_view> path) const {
    return command_path_.size() == path.size() &&
           std::equal(path.begin(), path.end(), command_path_.begin());
  }

  bool is(const std::vector<std::string_view> &path) const {
    return command_path_ == path;
  }

  std::string_view program_name() const { return program_name_; }

  const std::vector<std::string_view> &command_path() const {
    return command_path_;
  }

  std::optional<std::string_view> command_name() const {
    if (command_path_.empty()) {
      return std::nullopt;
    }

    return command_path_.back();
  }

  std::size_t positional_count() const { return positionals_.size(); }

  const std::vector<std::string_view> &positional_names() const {
    return positional_names_;
  }
};

} // namespace Cli
