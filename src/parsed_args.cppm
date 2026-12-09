module;

#include <expected>
#include <initializer_list>
#include <optional>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

export module cli:args;

import :types;

export namespace Cli {

class ArgsParser;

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
      std::vector<std::string_view> positional_names);

  std::optional<std::string_view> resolve_flag(std::string_view flag) const;
  std::optional<std::string_view> resolve_option(const Option &opt) const;

public:
  [[nodiscard]] std::optional<std::string_view> get(std::string_view flag) const;
  [[nodiscard]] std::optional<std::string_view> get(const Option &opt) const;

  [[nodiscard]] std::optional<std::string_view>
  get_string(std::string_view flag) const;
  [[nodiscard]] std::optional<std::string_view>
  get_string(const Option &opt) const;

  [[nodiscard]] std::optional<bool> get_bool(std::string_view flag) const;
  [[nodiscard]] std::optional<bool> get_bool(const Option &opt) const;

  [[nodiscard]] std::optional<int> get_int(std::string_view flag) const;
  [[nodiscard]] std::optional<int> get_int(const Option &opt) const;

  [[nodiscard]] std::optional<double> get_double(std::string_view flag) const;
  [[nodiscard]] std::optional<double> get_double(const Option &opt) const;

  [[nodiscard]] std::expected<std::string_view, ValidationError>
  expect_string(std::string_view flag) const;
  [[nodiscard]] std::expected<std::string_view, ValidationError>
  expect_string(const Option &opt) const;

  [[nodiscard]] std::expected<bool, ValidationError>
  expect_bool(std::string_view flag) const;
  [[nodiscard]] std::expected<bool, ValidationError>
  expect_bool(const Option &opt) const;

  [[nodiscard]] std::expected<int, ValidationError>
  expect_int(std::string_view flag) const;
  [[nodiscard]] std::expected<int, ValidationError>
  expect_int(const Option &opt) const;

  [[nodiscard]] std::expected<double, ValidationError>
  expect_double(std::string_view flag) const;
  [[nodiscard]] std::expected<double, ValidationError>
  expect_double(const Option &opt) const;

  [[nodiscard]] bool has(std::string_view flag) const;
  [[nodiscard]] bool has(const Option &opt) const;

  [[nodiscard]] std::optional<std::string_view>
  get_positional(std::size_t index) const;
  [[nodiscard]] std::optional<std::string_view>
  get_positional_named(std::string_view name) const;

  [[nodiscard]] bool is(std::string_view command) const;
  [[nodiscard]] bool is(std::initializer_list<std::string_view> path) const;
  [[nodiscard]] bool is(std::span<const std::string_view> path) const;
  [[nodiscard]] bool is(const std::vector<std::string_view> &path) const;

  [[nodiscard]] std::string_view program_name() const noexcept {
    return program_name_;
  }
  [[nodiscard]] const std::vector<std::string_view> &
  command_path() const noexcept {
    return command_path_;
  }
  [[nodiscard]] std::optional<std::string_view> command_name() const noexcept {
    if (command_path_.empty()) {
      return std::nullopt;
    }
    return command_path_.back();
  }
  [[nodiscard]] std::size_t positional_count() const noexcept {
    return positionals_.size();
  }
  [[nodiscard]] const std::vector<std::string_view> &
  positional_names() const noexcept {
    return positional_names_;
  }
  [[nodiscard]] const std::vector<std::string_view> &
  positionals() const noexcept {
    return positionals_;
  }
};

} // namespace Cli
